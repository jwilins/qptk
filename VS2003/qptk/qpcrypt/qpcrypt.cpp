// jwilins
// QPCrypt
// Decrypts and encrypts stg1-stg2.dat dialogue/script files of the hit shoot-'em-up QP Shooting

#define _CRT_SECURE_NO_WARNINGS

#include <string>
#include <stdio.h>
#include "stdint.h"
#include <sys/stat.h>

// Decrypt a script/dialogue file
int decryptDat(char inDatName[], char outDatName[])
{
	// Open input and output files
	FILE* inDat = fopen(inDatName, "rb");
	if (!inDat) {
		printf("File not found!\n");
		return -1;
	}

	// Read in encrypted data size
	uint32_t size = 0;
	fread(&size, sizeof(uint32_t), 1, inDat);

	FILE* outDat = fopen(outDatName, "wb");
	if (!outDat) {
		printf("Unable to open output file!\n");
		return -2;
	}

	const uint32_t filesize = size;
	// Read in encrypted file data
	char* encryptedBuffer = new char[filesize];
	fread(encryptedBuffer, filesize, 1, inDat);
	fclose(inDat);
	char* decryptedBuffer = new char[filesize];
	// Decrypt every byte in the file
	for (uint32_t index = 0; index < filesize; ++index, ++size) {
		uint8_t currByte = encryptedBuffer[index];
		decryptedBuffer[index] = size ^ ((currByte << 4) | (currByte >> 4) & 0xF);
	}
	// Write final data and close up
	fwrite(decryptedBuffer, filesize, 1, outDat);
	fclose(outDat);
	printf("File successfully decoded!\n");

	return 0;
}

// Encrypt a script/dialogue file
int encryptDat(char inDatName[], char outDatName[])
{
	// Open input and output files
	FILE* inDat = fopen(inDatName, "rb");
	if (!inDat) {
		printf("Input file not found!\n");
		return -1;
	}

	struct stat s;
	stat(inDatName, &s);
	uint32_t size = s.st_size;
	FILE* outDat = fopen(outDatName, "wb");
	if (!outDat) {
		printf("Unable to open output file!\n");
		return -2;
	}

	// Write size of script data
	fwrite(&size, sizeof(uint32_t), 1, outDat);

	const uint32_t filesize = size;
	// Read in decrypted file data
	uint8_t* decryptedBuffer = new uint8_t[filesize];
	fread(decryptedBuffer, filesize, 1, inDat);
	fclose(inDat);
	uint8_t* encryptedBuffer = new uint8_t[filesize];
	// Encrypt every byte in the file
	for (uint32_t index = 0; index < filesize; ++index, ++size) {
		uint8_t currByte = decryptedBuffer[index];
		uint8_t xoredByte = size ^ currByte;
		// Swap endianness
		encryptedBuffer[index] = ((xoredByte << 4) & 0xF0) | ((xoredByte >> 4) & 0x0F);
	}
	// Write final data and close up
	fwrite(encryptedBuffer, filesize, 1, outDat);
	fclose(outDat);
	printf("File successfully encoded!\n");

	return 0;
}

// Print program usage
void printUsage(char exeName[])
{
	printf("Usage: %s decrypt in_dat out_file\n", exeName);
	printf("OR     %s encrypt in_file out_dat\n", exeName);
}

int main(int argc, char* argv[])
{
	if (argc < 4) {
		printUsage(argv[0]);
		return 0;
	}

	std::string option = argv[1];

	if (option == "decrypt") {
		return decryptDat(argv[2], argv[3]);
	}
	else if (option == "encrypt") {
		return encryptDat(argv[2], argv[3]);
	}
	else {
		printUsage(argv[0]);
		return 0;
	}
}