/*
 * board_identity.h
 *
 *  Created on: 4 gru 2026
 *      Author: w-dar
 */

#ifndef BOARD_IDENTITY_H_
#define BOARD_IDENTITY_H_

#include <stdint.h>
#include <stdbool.h>

#define BOARD_ID_FLASH_ADDR 0x080E0000UL;

bool BoardIdentity_IsEmpty(void);
bool BoardIdentity_ReadSerial(char serial[11]);



#endif /* BOARD_IDENTITY_H_ */
