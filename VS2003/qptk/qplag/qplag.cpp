// jwilins (and some algorithm from original LAG and TWINTAIL LOVERS libraries by Haniwa)
// QPLAG
// Extracts and repacks LAG graphic files from the hit shoot-'em-up QP Shooting
// (and other early Orange Juice games)

#define _CRT_SECURE_NO_WARNINGS
#define _CRT_NON_CONFORMING_SWPRINTFS

//Include needed headers
#include <stdio.h>
#include "stdint.h"
#include <string>
#include <Windows.h>

// QP packfile (LAG) entry
struct LAGFileInfo {
	char filename[16];
	uint32_t width;
	uint32_t height;
	uint32_t pixelFormat;	// Always 2 for QP's A16R16G16B16 LAG images
	uint32_t filesize;
};

// 32-bit image
struct PIXELDATA32 {
	unsigned char b;
	unsigned char g;
	unsigned char r;
	unsigned char a;
};

// 64-bit image
struct PIXELDATA64 {
	unsigned short b;
	unsigned short g;
	unsigned short r;
	unsigned short a;
};

// DirectX surface header infos
struct DDPixelFormat {
	uint32_t structsize;	// 32 bytes
	uint32_t flags;
	uint32_t fourCC;
	uint32_t rgbBitCount;
	uint32_t rBitMask;
	uint32_t gBitMask;
	uint32_t bBitMask;
	uint32_t rgbAlphaBitMask;
};

struct DDCaps {
	uint32_t dwCaps1;
	uint32_t dwCaps2;
	uint32_t reserved[2];
};

struct DDSHeader {
	uint32_t magic;	// DDS 
	uint32_t structsize;	// 124 bytes
	uint32_t flags;
	uint32_t height;
	uint32_t width;
	uint32_t pitchOrLinearSize;
	uint32_t depth;
	uint32_t mipMapCount;
	uint32_t reserved1[11];
	DDPixelFormat pixelFormat;
	DDCaps ddsCaps;
	uint32_t reserved2;
};

// Extract a packfile
int extract(char datName[], char folderName[], bool useDDS)
{
	// Convert folder name to wide char array
	int wideFolderNameLen = MultiByteToWideChar(437, 0, folderName, -1, NULL, 0);
	wchar_t* wideFolderName = new wchar_t[wideFolderNameLen];
	MultiByteToWideChar(437, 0, folderName, -1, wideFolderName, wideFolderNameLen);

	// Open packfile with name given by user
	FILE* packfile = fopen(datName, "rb");
	if (packfile == NULL) {
		printf("Error opening packfile\n");
		return -1;
	}

	// Check for proper packfile magic
	uint32_t magic = 0;
	fread(&magic, sizeof(uint32_t), 1, packfile);
	if (magic != '\x00GAL')	{	//LAG\x00
		printf("Not a valid packfile!\n");
		return -2;
	}

	// Skip 4 empty bytes
	fseek(packfile, 4, SEEK_CUR);

	// Create directory provided by user if nonexistent
	if (CreateDirectoryA(folderName, NULL) == 0 
		&& GetLastError() != ERROR_ALREADY_EXISTS) {
		printf("Unable to create given directory!\n");
		return -6;
	}

	// File extraction loop
	while (true) {
		// Read in file header info
		LAGFileInfo currLAGInfo = { 0 };
		fread(&currLAGInfo, sizeof(LAGFileInfo), 1, packfile);

		// Break out of loop if there's no more data to read
		if (feof(packfile)) {
			break;
		}

		printf("Unpacking %s...\n", currLAGInfo.filename);
		
		// Create graphic headers
		DDSHeader currDDSHeader = { 0 };
		BITMAPFILEHEADER bmpfh = { 0 };
		BITMAPINFOHEADER bmpih = { 0 };
		if (useDDS) {
			// Initialize DDS surface header
			currDDSHeader.magic = '\x20SDD';	// DDS\x20
			currDDSHeader.structsize = 0x7C;	// 124 bytes
			currDDSHeader.flags = 0x1007;
			currDDSHeader.width = currLAGInfo.width;
			currDDSHeader.height = currLAGInfo.height;

			currDDSHeader.pixelFormat.structsize = 0x20;	// 32 bytes
			currDDSHeader.pixelFormat.flags = 0x04;
			currDDSHeader.pixelFormat.fourCC = 0x24;	// A16B16G16R16 code

			currDDSHeader.ddsCaps.dwCaps1 = 0x1000;
		}
		else {
			// Prepare 32-bit bitmap header
			bmpfh.bfType = ('B' << 0) | ('M' << 8);
			bmpfh.bfSize = (currLAGInfo.width * currLAGInfo.height * sizeof(PIXELDATA32))
				+ sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
			bmpfh.bfReserved1 = 0;
			bmpfh.bfReserved2 = 0;
			bmpfh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

			bmpih.biSize = sizeof(BITMAPINFOHEADER);
			bmpih.biWidth = currLAGInfo.width;
			bmpih.biHeight = currLAGInfo.height;
			bmpih.biPlanes = 1;
			bmpih.biBitCount = 32;
			bmpih.biCompression = 0;
			bmpih.biSizeImage = 0;
			bmpih.biXPelsPerMeter = 0;
			bmpih.biYPelsPerMeter = 0;
			bmpih.biClrUsed = 0;
			bmpih.biClrImportant = 0;
		}

		// Prepare output file name
		// Convert filename to wide char array
		int wideFilenameLen = MultiByteToWideChar(932, 0, currLAGInfo.filename, -1, NULL, 0);
		wchar_t* wideFilename = new wchar_t[wideFilenameLen];
		MultiByteToWideChar(932, 0, currLAGInfo.filename, -1, wideFilename, wideFilenameLen);
		wchar_t outFileName[MAX_PATH];
		swprintf(outFileName, useDDS ? L"%ls\\%s.dds" : L"%ls\\%s.bmp", wideFolderName, 
			wideFilename);
		delete[] wideFilename;
		FILE* outFile = _wfopen(outFileName, L"wb");
		if (!outFile) {
			printf("Unable to open output file!\n");
			return -5;
		}

		// Read in original 64-bit pixel data
		PIXELDATA64* pData = new PIXELDATA64[currLAGInfo.width * currLAGInfo.height];
		fread(pData, currLAGInfo.filesize, 1, packfile);
		if (useDDS) {
			// Write DDS header
			fwrite(&currDDSHeader, sizeof(DDSHeader), 1, outFile);
			for (uint32_t y = 0; y < currLAGInfo.height; y++) {
				for (uint32_t x = 0; x < currLAGInfo.width; x++) {
					// Swap red and blue
					unsigned short bakRed = (pData)[x + y * currLAGInfo.width].r;
					(pData)[x + y * currLAGInfo.width].r = (pData)[x + y * currLAGInfo.width].b;
					(pData)[x + y * currLAGInfo.width].b = bakRed;
				}
			}
			// Write corrected A16B16G16R16 image data
			fwrite(pData, sizeof(PIXELDATA64), currLAGInfo.width * currLAGInfo.height, outFile);
		}
		else {
			// Write bitmap header
			fwrite(&bmpfh, sizeof(BITMAPFILEHEADER), 1, outFile);
			fwrite(&bmpih, sizeof(BITMAPINFOHEADER), 1, outFile);
			// Convert the given 64-bit bitmap to 32-bit
			PIXELDATA32* data = new PIXELDATA32[currLAGInfo.width * currLAGInfo.height];
			for (uint32_t y = 0; y < currLAGInfo.height; y++) {
				// Read y from image data bottom-up
				uint32_t srcY = currLAGInfo.height - 1 - y;
				for (uint32_t x = 0; x < currLAGInfo.width; x++) {
					// Convert 64-bit pixel to 32-bit, bottom-to-top
					(data)[x + y * currLAGInfo.width].a = (unsigned char)(((pData)[x + srcY * currLAGInfo.width].a) * 0xFF / 0xFFFF);
					(data)[x + y * currLAGInfo.width].r = (unsigned char)(((pData)[x + srcY * currLAGInfo.width].r) * 0xFF / 0xFFFF);
					(data)[x + y * currLAGInfo.width].g = (unsigned char)(((pData)[x + srcY * currLAGInfo.width].g) * 0xFF / 0xFFFF);
					(data)[x + y * currLAGInfo.width].b = (unsigned char)(((pData)[x + srcY * currLAGInfo.width].b) * 0xFF / 0xFFFF);
				}
			}
			// Write converted image data
			fwrite(data, sizeof(PIXELDATA32), currLAGInfo.width * currLAGInfo.height, outFile);
			delete[] data;
		}
		delete[] pData;
		fclose(outFile);
	}

	fclose(packfile);
	delete[] wideFolderName;
	printf("Files successfully unpacked!\n");
	return 0;
}

// Pack a LAG packfile
int pack(char folderName[], char datName[], bool useDDS)
{
	WIN32_FIND_DATAW ffd;
	HANDLE hFind = INVALID_HANDLE_VALUE;
	int wideFolderNameLen = MultiByteToWideChar(437, 0, folderName, -1, NULL, 0);
	wchar_t* wideFolderName = new wchar_t[wideFolderNameLen];
	MultiByteToWideChar(437, 0, folderName, -1, wideFolderName, wideFolderNameLen);
	// Prepare BMP/DDS search path
	wchar_t searchPath[MAX_PATH];
	swprintf(searchPath, L"%ls\\*.%ls", wideFolderName, useDDS ? L"dds" : L"bmp");

	// Find first BMP (or DDS) file in given path
	hFind = FindFirstFileW(searchPath, &ffd);
	if (hFind == INVALID_HANDLE_VALUE) {
		printf("Given folder not found...\n");
		return -3;
	}

	// Write packfile header
	FILE* packfile = fopen(datName, "wb");
	if (packfile == NULL) {
		printf("Error opening output packfile!\n");
		return -4;
	}
	fwrite("LAG\x0\x0\x0\x0\x0", 8, 1, packfile);

	// For each file in the given directory (File packing loop)
	do {
		// Open current file
		wchar_t inFilePath[MAX_PATH];
		swprintf(inFilePath, L"%ls\\%ls", wideFolderName, ffd.cFileName);
		FILE* inFile = _wfopen(inFilePath, L"rb");
		if (inFile == NULL) {
			printf("Error opening file in directory\n");
			return -4;
		}

		int byteCount = WideCharToMultiByte(932, 0, ffd.cFileName, -1, NULL, 0, NULL, NULL);
		char* charFilename = new char[byteCount];
		// Store wide filename as char array with proper Shift-JIS encoding
		WideCharToMultiByte(932, 0, ffd.cFileName, -1, charFilename,
			byteCount, NULL, NULL);
		printf("Packing %s...\n", charFilename);

		// Collect info for LAG file
		LAGFileInfo currLAGInfo = { 0 };
		std::string filename = charFilename;
		delete[] charFilename;
		// Erase file extension to store in LAG
		filename.erase(filename.find_last_of('.'));
		filename.copy(currLAGInfo.filename, 16);
		currLAGInfo.pixelFormat = 2;	// A16R16G16B16

		if (useDDS) {
			// Read in DDS file header
			DDSHeader currDDSHeader = { 0 };
			fread(&currDDSHeader, sizeof(DDSHeader), 1, inFile);

			// Collect other LAG file info
			currLAGInfo.width = currDDSHeader.width;
			currLAGInfo.height = currDDSHeader.height;
			// Store destination file size using image/pixel size
			currLAGInfo.filesize = currDDSHeader.width * currDDSHeader.height * sizeof(PIXELDATA64);
			fwrite(&currLAGInfo, sizeof(LAGFileInfo), 1, packfile);

			// Read in source pixel data
			PIXELDATA64* pData = new PIXELDATA64[currLAGInfo.width * currLAGInfo.height];
			fread(pData, currLAGInfo.filesize, 1, inFile);
			for (uint32_t y = 0; y < currLAGInfo.height; y++) {
				for (uint32_t x = 0; x < currLAGInfo.width; x++) {
					// Swap red and blue
					unsigned short bakRed = (pData)[x + y * currLAGInfo.width].r;
					(pData)[x + y * currLAGInfo.width].r = (pData)[x + y * currLAGInfo.width].b;
					(pData)[x + y * currLAGInfo.width].b = bakRed;
				}
			}
			// Write corrected image data
			fwrite(pData, sizeof(PIXELDATA64), currLAGInfo.width * currLAGInfo.height, packfile);
			delete[] pData;
		}
		else {
			// Read in bitmap file header
			BITMAPFILEHEADER bmpfh = { 0 };
			BITMAPINFOHEADER bmpih = { 0 };
			fread(&bmpfh, sizeof(BITMAPFILEHEADER), 1, inFile);
			fread(&bmpih, sizeof(BITMAPINFOHEADER), 1, inFile);

			// Collect other LAG file info
			currLAGInfo.width = bmpih.biWidth;
			currLAGInfo.height = bmpih.biHeight;
			// Store destination file size using image/pixel size
			currLAGInfo.filesize = bmpih.biWidth * bmpih.biHeight * sizeof(PIXELDATA64);
			fwrite(&currLAGInfo, sizeof(LAGFileInfo), 1, packfile);

			// Read in source pixel data
			PIXELDATA32* pData = new PIXELDATA32[currLAGInfo.width * currLAGInfo.height];
			fread(pData, sizeof(PIXELDATA32), bmpih.biWidth * bmpih.biHeight, inFile);
			// Convert the given 32-bit bitmap to 64-bit
			PIXELDATA64* data = new PIXELDATA64[currLAGInfo.width * currLAGInfo.height];
			for (uint32_t y = 0; y < currLAGInfo.height; ++y) {
				// Read y from source image bottom-up
				uint32_t srcY = currLAGInfo.height - 1 - y;
				for (uint32_t x = 0; x < currLAGInfo.width; ++x) {
					// Convert each pixel from 32 to 64-bit, bottom-to-top
					(data)[x + y * currLAGInfo.width].a = (unsigned short)(((pData)[x + srcY * currLAGInfo.width].a) * 0xFFFF / 0xFF);
					(data)[x + y * currLAGInfo.width].r = (unsigned short)(((pData)[x + srcY * currLAGInfo.width].r) * 0xFFFF / 0xFF);
					(data)[x + y * currLAGInfo.width].g = (unsigned short)(((pData)[x + srcY * currLAGInfo.width].g) * 0xFFFF / 0xFF);
					(data)[x + y * currLAGInfo.width].b = (unsigned short)(((pData)[x + srcY * currLAGInfo.width].b) * 0xFFFF / 0xFF);
				}
			}
			// Write converted image data
			fwrite(data, sizeof(PIXELDATA64), currLAGInfo.width * currLAGInfo.height, packfile);
			delete[] pData;
			delete[] data;
		}
		fclose(inFile);
	} while (FindNextFileW(hFind, &ffd));

	fclose(packfile);
	printf("Files successfully packed!\n");

	return 0;
}

// Print program usage
void printUsage(char exeName[])
{
	printf("Usage: %s extract in_dat out_folder (--dds)\n", exeName);
	printf("OR     %s pack in_folder out_dat (--dds)\n", exeName);
}

// Main program
int main(int argc, char *argv[])
{
	// Force console output to Shift-JIS
	SetConsoleOutputCP(932);

	if (argc < 4) {
		printUsage(argv[0]);
		return 0;
	}

	std::string option = argv[1];

	if (option == "extract") {
		if (argc > 4) {
			std::string ddsOption = argv[4];
			if (ddsOption == "--dds") {
				return extract(argv[2], argv[3], true);
			}
		}
		return extract(argv[2], argv[3], false);
	}
	else if (option == "pack") {
		if (argc > 4) {
			std::string ddsOption = argv[4];
			if (ddsOption == "--dds") {
				return pack(argv[2], argv[3], true);
			}
		}
		return pack(argv[2], argv[3], false);
	}
	else {
		printUsage(argv[0]);
		return 0;
	}
}