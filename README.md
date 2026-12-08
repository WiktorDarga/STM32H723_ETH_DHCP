# STM32H723ZG — obsługa DHCP i automatyczne generowanie adresów MAC

## 1. Schemat działania:

```text
Numer seryjny z naklejki NUCLEO
                |
                v
Flash STM32 — 0x080E0000
                |
                v
BoardIdentity_ReadSerial()
                |
                v
Generowanie indywidualnego MAC
                |
                v
Inicjalizacja Ethernet (LwIP)
                |
                v
Klient DHCP → istniejący serwer DHCP
                |
                v
Przydzielenie adresu IPv4
```
## 2. Zmodyfikowane pliki projektu

| Plik | Wprowadzone zmiany |
|---|---|
| `*.ioc` | Włączenie `LWIP_DHCP` w konfiguracji LwIP |
| `LWIP/App/lwip.c` | Uruchamianie klienta DHCP przez `dhcp_start()` oraz wyłączenie wcześniejszego ręcznego ustawiania IP |
| `LWIP/Target/ethernetif.c` | Odczytywanie numeru seryjnego z Flash i generowanie MAC w sekcji `USER CODE BEGIN MACADDRESS` |
| `Core/Inc/board_identity.h` | Adres sektora identyfikacyjnego oraz deklaracje funkcji |
| `Core/Src/board_identity.c` | Sprawdzanie znacznika `BID1` i odczytywanie numeru seryjnego |
| `STM32H723ZGTX_FLASH.ld` | Zmniejszenie obszaru programu z 1024 KB do 896 KB |

### 2.1. Konfiguracja DHCP

W pliku `.ioc`:

**Middleware and Software Packs → LWIP → Key Options → LWIP_DHCP = Enabled**

Po wygenerowaniu kodu należy upewnić się, że `MX_LWIP_Init()` w `LWIP/App/lwip.c` uruchamia klienta DHCP, np. przez:

```c
dhcp_start(&gnetif);
```

### 2.2. Generowanie MAC — `ethernetif.c`

W sekcji `USER CODE BEGIN MACADDRESS` odczytywany jest numer z Flash:

```c
char serial[11];

if (!BoardIdentity_ReadSerial(serial))
{
    Error_Handler();
}
```

Następnie numer jest kodowany do 40-bitowej wartości, z której tworzony jest MAC.

Fragment przypisujący poszczególne bajty:

```c
MACAddr[0] = 0x02;
MACAddr[1] = (uint8_t)(code >> 32);
MACAddr[2] = (uint8_t)(code >> 24);
MACAddr[3] = (uint8_t)(code >> 16);
MACAddr[4] = (uint8_t)(code >> 8);
MACAddr[5] = (uint8_t)(code);
```

Zmienna `code` jest obliczana z całego numeru seryjnego: litera `A–Z` stanowi początkową wartość `0–25`, a następnie dopisywanych jest dziewięć cyfr dziesiętnych.

Pierwszy bajt `0x02` oznacza indywidualny, lokalnie administrowany adres MAC.

Przykład:

| Numer z naklejki | Wygenerowany MAC |
|---|---|
| `A261100190` | `02:00:0F:90:12:9E` |

Obecna implementacja zakłada format **jedna wielka litera A–Z i dokładnie dziewięć cyfr**. W przypadku innego formatu numerów należy dostosować algorytm i jego walidację.

Kod wyznaczający MAC musi zostać wykonany przed `HAL_ETH_Init()`.

### 2.3. Odczyt identyfikatora — `board_identity.c`

Numer jest przechowywany od adresu:

```c
#define BOARD_ID_FLASH_ADDR 0x080E0000UL
```

Funkcja:

```c
bool BoardIdentity_ReadSerial(char serial[11]);
```

sprawdza obecność znacznika `BID1`, odczytuje 10 znaków numeru seryjnego, dodaje znak kończący `\0` i zwraca `true` w przypadku poprawnego odczytu.

Jeżeli rekord nie jest poprawny, funkcja zwraca `false`, a podczas inicjalizacji Ethernetu wywoływany jest `Error_Handler()`.

### 2.4. Rezerwacja Flash — plik linkera

W pliku `STM32H723ZGTX_FLASH.ld` zmieniono:

```ld
FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 896K
```

Ostatni sektor Flash, rozpoczynający się pod adresem `0x080E0000`, pozostaje poza obszarem programu.

## 3. Przygotowanie nowej NUCLEO — skrypt PowerShell

Przed pierwszym uruchomieniem nowej płytki należy zapisać jej numer z naklejki w pamięci Flash.

Poniższy skrypt generuje plik `.bin` o długości dokładnie 32 bajtów.

**Skrypt do PowerShell (jedna linia):**

```powershell
$serial="???????????"; if ($serial -cnotmatch '^[A-Z][0-9]{9}$') { throw "Nieprawidlowy numer seryjny" }; $data=[byte[]]::new(32); for($i=0;$i -lt 32;$i++){$data[$i]=255}; [System.Text.Encoding]::ASCII.GetBytes("BID1$serial").CopyTo($data,0); [System.IO.File]::WriteAllBytes((Join-Path (Get-Location).Path "board_id_$serial.bin"),$data)
```

**Przed wykonaniem należy zmienić `???????????` na rzeczywisty numer nowej płytki.**

Plik zostanie zapisany w bieżącym katalogu PowerShell.

Struktura pliku:

| Bajty | Zawartość |
|---|---|
| 0–3 | `BID1` |
| 4–13 | Numer seryjny z naklejki |
| 14–31 | Wypełnienie `0xFF` |

## 4. Programowanie numeru seryjnego

Do zaprogramowania rekordu używany jest **STM32CubeProgrammer**.

1. Podłączyć nową płytkę przez ST-LINK.
2. Uruchomić STM32CubeProgrammer i połączyć się z mikrokontrolerem.
3. Sprawdzić zawartość pamięci od `0x080E0000`.
4. Upewnić się, że obszar docelowy jest pusty (`0xFF`). Jeśli nie jest, sprawdzić istniejące dane przed jakimkolwiek kasowaniem.
5. Otworzyć zakładkę **Erasing & Programming** i wybrać wygenerowany plik BIN.
6. Ustawić adres początkowy `0x080E0000`.
7. Dla pustego obszaru użyć **Skip flash erase before programming** i **Verify after programming**.
8. Zaprogramować i zweryfikować zapis.

Następnie można wgrać wspólny firmware do płytki. Numer seryjny nie wymaga ponownego zapisywania podczas zwykłej aktualizacji programu, o ile sektor identyfikacyjny nie zostanie skasowany.

## 5. Sprawdzanie przydzielonego IP

Po uruchomieniu programu NUCLEO automatycznie podejmuje próbę uzyskania adresu z serwera DHCP.

Adres można sprawdzić:

- **Na serwerze DHCP** 
- **W STM32CubeIDE** — przez odczyt `gnetif.ip_addr.addr` w oknie Expressions po zakończeniu negocjacji DHCP.

Podczas odczytu w debuggerze należy najpierw pozwolić procesorowi pracować (`Resume`), a następnie użyć `Suspend`. Wartość `gnetif.ip_addr.addr` jest 32-bitową liczbą, którą należy przeliczyć na zapis IPv4.
