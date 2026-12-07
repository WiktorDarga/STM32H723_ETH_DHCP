/*
 * board_identity.c
 *
 *  Created on: 4 gru 2026
 *      Author: w-dar
 */

#include "board_identity.h"

bool BoardIdentity_IsEmpty(void)
{
	const uint32_t *flash_word =(const uint32_t*)BOARD_ID_FLASH_ADDR;

	return *flash_word ==0xFFFFFFFF;
}

bool BoardIdentity_ReadSerial(char serial[11])
{
	const char *flash =(const char*)BOARD_ID_FLASH_ADDR;

	if(flash[0] != 'B' ||
	   flash[1] != 'I' ||
	   flash[2] != 'D' ||
	   flash[3] != '1' )
	{
		return false;
	}

	for (uint8_t i = 0; i < 10; i++)
	{
		serial[i] = flash[4 + i];
	}

	serial[10] = '\0';

	return true;
}
