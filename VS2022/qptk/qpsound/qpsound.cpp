// jwilins
// QPSound
// Extracts and repacks sound effect packfiles from early Orange Juice games

#define _CRT_SECURE_NO_WARNINGS
#define _CRT_NON_CONFORMING_SWPRINTFS

//Include needed headers
#include <stdio.h>
#include "stdint.h"
#include <string>
#include <Windows.h>

// Sound packfile entry
struct SndFileHeader {
	uint32_t sndSize;
	char* filename;
	uint32_t wavFmtSize;	// 18 bytes (WAVEFORMATEX size)
	WAVEFORMATEX sndInfo;
};

// WAV file header
struct WAVHeader {
	uint32_t magic;	// RIFF 
	uint32_t filesize;
	uint32_t type;	// WAVE
	uint32_t fmtChunk;	// fmt 
	uint32_t fmtDataLen;	// 16 bytes
	uint16_t formatType;
	uint16_t channels;
	uint32_t sampleRate;
	uint32_t byteRate;
	uint16_t blockAlign;
	uint16_t bitsPerSample;
	uint32_t dataChunk;	// data
	uint32_t dataSize;
};

// Extract a sound packfile
int extractSound(char pakName[], char folderName[])
{
	// Open packfile with name given by user
	FILE* packfile = fopen(pakName, "rb");
	if (!packfile) {
		printf("Error opening packfile\n");
		return -1;
	}

	// Create directory provided by user if nonexistent
	if (CreateDirectoryA(folderName, NULL) == 0
		&& GetLastError() != ERROR_ALREADY_EXISTS) {
		printf("Unable to create given directory!\n");
		return -6;
	}

	// File extraction loop
	while (true) {
		// Read in packed sound header info
		SndFileHeader currSndHeader = { 0 };
		fread(&currSndHeader.sndSize, sizeof(currSndHeader.sndSize), 1, packfile);
		// Break out of loop if there's no more data to read
		if (feof(packfile)) {
			break;
		}

		// Read filename until null terminator
		char currChar = ' ';
		std::string filename = "";
		do {
			currChar = fgetc(packfile);
			if (currChar == '\x00') break;
			filename.push_back(currChar);
		} while (true);
		uint32_t filenameLen = filename.length() + 1;
		currSndHeader.filename = new char[filenameLen];
		memcpy(currSndHeader.filename, filename.c_str(), filenameLen);
		// Convert filename to proper wide Shift-JIS
		int wideNameLen = MultiByteToWideChar(932, 0, currSndHeader.filename, -1, NULL, 0);
		wchar_t* wideFilename = new wchar_t[wideNameLen];
		MultiByteToWideChar(932, 0, currSndHeader.filename, filenameLen, wideFilename, wideNameLen);

		// Read in other sound info
		fread(&currSndHeader.wavFmtSize, sizeof(uint32_t), 1, packfile);
		fread(&currSndHeader.sndInfo, sizeof(currSndHeader.sndInfo), 1, packfile);
		currSndHeader.sndInfo.cbSize = 0;

		printf("Unpacking %s...\n", currSndHeader.filename);
		delete[] currSndHeader.filename;

		// Read in main file data
		size_t soundSize = currSndHeader.sndSize;
		char* currFileData = new char[soundSize];
		fread(currFileData, soundSize, 1, packfile);

		// Reconstruct wave file header
		WAVHeader currWAVHeader = { 0 };
		currWAVHeader.magic = 'FFIR';	// RIFF 
		currWAVHeader.type = 'EVAW';	// WAVE
		currWAVHeader.fmtChunk = ' tmf';	// fmt 
		currWAVHeader.fmtDataLen = 0x10;	// 16 bytes
		currWAVHeader.dataChunk = 'atad';	// data
		currWAVHeader.dataSize = currSndHeader.sndSize;
		currWAVHeader.filesize = currWAVHeader.dataSize + sizeof(WAVHeader);
		currWAVHeader.formatType = currSndHeader.sndInfo.wFormatTag;
		currWAVHeader.channels = currSndHeader.sndInfo.nChannels;
		currWAVHeader.sampleRate = currSndHeader.sndInfo.nSamplesPerSec;
		currWAVHeader.byteRate = currSndHeader.sndInfo.nAvgBytesPerSec;
		currWAVHeader.blockAlign = currSndHeader.sndInfo.nBlockAlign;
		currWAVHeader.bitsPerSample = currSndHeader.sndInfo.wBitsPerSample;

		// Write output file with proper wave header
		wideNameLen = MultiByteToWideChar(437, 0, folderName, -1, NULL, 0);
		wchar_t* wideFolderName = new wchar_t[wideNameLen];
		MultiByteToWideChar(437, 0, folderName, -1, wideFolderName, wideNameLen);
		wchar_t outFileName[MAX_PATH];
		swprintf(outFileName, L"%ls\\%ls", wideFolderName, wideFilename);
		FILE* outFile = _wfopen(outFileName, L"wb");
		if (!outFile) {
			printf("Unable to open output file!\n");
			return -5;
		}
		fwrite(&currWAVHeader, sizeof(WAVHeader), 1, outFile);
		fwrite(currFileData, currSndHeader.sndSize, 1, outFile);
		delete[] currFileData;
		delete[] wideFilename;
		delete[] wideFolderName;
		fclose(outFile);
	}

	fclose(packfile);
	printf("Files successfully unpacked!\n");
	return 0;
}

// Pack a sound packfile
int packSound(char folderName[], char pakName[])
{
	WIN32_FIND_DATAW ffd;
	HANDLE hFind = INVALID_HANDLE_VALUE;
	// Convert given folder name to wide char string
	int wideFolderNameLen = MultiByteToWideChar(437, 0, folderName, -1, NULL, 0);
	wchar_t* wideFolderName = new wchar_t[wideFolderNameLen];
	MultiByteToWideChar(437, 0, folderName, -1, wideFolderName, wideFolderNameLen);
	wchar_t searchPath[MAX_PATH];
	swprintf(searchPath, L"%ls\\*.wav", wideFolderName);

	// Find first WAV file in given path
	hFind = FindFirstFileW(searchPath, &ffd);
	if (hFind == INVALID_HANDLE_VALUE) {
		printf("Given folder not found...\n");
		return -3;
	}

	// Open output packfile
	FILE* packfile = fopen(pakName, "wb");
	if (!packfile) {
		printf("Error opening packfile\n");
		return -1;
	}
	// For each WAV file in the given directory (File packing loop)
	do {
		wchar_t inFilePath[MAX_PATH];
		swprintf(inFilePath, L"%ls\\%ls", wideFolderName, ffd.cFileName);
		FILE* inFile = _wfopen(inFilePath, L"rb");
		if (!inFile) {
			printf("Error opening file in directory\n");
			return -4;
		}

		// Skip wave header until format header
		uint32_t chunk = 0;
		do {
			fread(&chunk, sizeof(uint32_t), 1, inFile);
		} while (chunk != ' tmf');	// fmt 
		uint32_t fmtDataSize = 0;
		fread(&fmtDataSize, sizeof(uint32_t), 1, inFile);

		// Collect info for packed sound file header
		SndFileHeader currSndHeader = { 0 };
		int byteCount = WideCharToMultiByte(932, 0, ffd.cFileName, -1, NULL, 0, NULL, NULL);
		currSndHeader.filename = new char[byteCount];
		// Store wide filename as char array with proper Shift-JIS encoding
		WideCharToMultiByte(932, 0, ffd.cFileName, -1, currSndHeader.filename,
			byteCount, NULL, NULL);
		printf("Packing sound %s...\n", currSndHeader.filename);
		// Read in wave format header
		fread(&currSndHeader.sndInfo, sizeof(WAVEFORMATEX) - sizeof(WORD), 1, inFile);
		currSndHeader.sndInfo.cbSize = 0;
		currSndHeader.wavFmtSize = 0x12;	// 18 bytes
		fseek(inFile, fmtDataSize - (sizeof(WAVEFORMATEX) - sizeof(WORD)), SEEK_SET);

		// Skip wave header until data header
		do {
			fread(&chunk, sizeof(uint32_t), 1, inFile);
		} while (chunk != 'atad');	// data

		// Read in sound size
		fread(&currSndHeader.sndSize, sizeof(uint32_t), 1, inFile);

		// Read in main sound data
		char* currSndData = new char[currSndHeader.sndSize];
		size_t sndSize = currSndHeader.sndSize;
		fread(currSndData, sndSize, 1, inFile);

		// Write packed sound file header
		fwrite(&currSndHeader.sndSize, sizeof(uint32_t), 1, packfile);
		fwrite(currSndHeader.filename, strlen(currSndHeader.filename) + 1, 1, packfile);
		fwrite(&currSndHeader.wavFmtSize, sizeof(uint32_t), 1, packfile);
		fwrite(&currSndHeader.sndInfo, sizeof(WAVEFORMATEX), 1, packfile);
		fwrite(currSndData, currSndHeader.sndSize, 1, packfile);
		delete[] currSndData;
		delete[] currSndHeader.filename;
		fclose(inFile);
	} while (FindNextFileW(hFind, &ffd));

	delete[] wideFolderName;

	fclose(packfile);
	printf("Files successfully packed!\n");

	return 0;
}

// Print program usage
void printUsage(char exeName[])
{
	printf("Usage: %s extract in_dat out_folder\n", exeName);
	printf("OR     %s pack in_folder out_dat\n", exeName);
}

// Main program
int main(int argc, char* argv[])
{
	// Force console output to Shift-JIS
	SetConsoleOutputCP(932);

	if (argc < 4) {
		printUsage(argv[0]);
		return 0;
	}

	std::string option = argv[1];

	if (option == "extract") {
		return extractSound(argv[2], argv[3]);
	}
	else if (option == "pack") {
		return packSound(argv[2], argv[3]);
	}
	else {
		printUsage(argv[0]);
		return 0;
	}
}