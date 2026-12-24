#include <stdio.h>
#include <string.h>

#include "../SHA1.h"
#include "samp_auth.h"

// The same in every client from 0.3.7-R1 to R5 and in 0.3.DL.
static const unsigned char AuthMask[20] =
{
	0x73, 0xA9, 0xB8, 0xB5, 0xC1, 0x8C, 0x1C, 0x1C, 0x1C, 0x1C,
	0xDA, 0xDB, 0xDC, 0x07, 0xC8, 0xA8, 0x98, 0x01, 0x80, 0x0C
};

void CalcAuthKey(const char *szChallenge, char (&szKey)[41])
{
	unsigned char hash[20];
	CSHA1 sha1;
	sha1.Reset();
	sha1.Update((unsigned char *)szChallenge, (unsigned int)strlen(szChallenge));
	sha1.Final();
	sha1.GetHash(hash);

	// The client uses the hash as five little-endian integers, so each group of 4 bytes is reversed.
	for(int i = 0; i < 20; i++)
		sprintf(&szKey[i * 2], "%02X", hash[i ^ 3] ^ AuthMask[i]);
}
