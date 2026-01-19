# qptk

Modding toolkit for QP Shooting and other (pre-2012) Orange Juice games, like Suguri, Flying Red Barrel, old versions of 100% Orange Juice, etc...

Supports LAG graphic archives (.dat), sound effect archives (.dat/.pak), and stage/dialogue scripts (.dat).

Compatible with Windows 95-XP (qp\*ret) and Windows Vista-11 (qp\*), with Linux support being considered

To use properly on Windows 9x, run the [Microsoft Layer for Unicode Redistributable](https://web.archive.org/web/20041210120000id_/https://download.microsoft.com/download/b/7/5/b75eace3-00e2-4aa0-9a6f-0b6882c71642/unicows.exe) and browse to the folder where qptk is for extraction, when prompted.

## Usage

### qplag

For LAG extraction and packing with `qplag`:

Usage: ```qplag extract in_dat out_folder (--dds)```

OR     ```qplag pack in_folder out_dat (--dds)```

`qplag` extracts graphics to 32-bit bitmaps with an alpha channel for transparency by default. The --dds option extracts them to 64-bit DirectX DDS surfaces instead, which tend to show transparency more clearly, but are not compatible with many photo editors. If --dds is used when extracting, make sure to use --dds when packing, too.

### qpsound

For sound effect extraction and packing with `qpsound`:

Usage: ```qpsound extract in_dat out_folder```

OR     ```qpsound pack in_folder out_dat```

These sound effects are ordinary WAV files. Use a preferred audio editor or simply replace them to edit.

### qpcrypt

For script decryption and encryption with `qpcrypt`:

Usage: ```qpcrypt decrypt in_dat out_file```

OR     ```qpcrypt encrypt in_file out_dat```

These script files are often combinations of stage scripts and dialogue. It is recommended to use a hex editor that displays the dialogue in these files as proper Shift-JIS, such as [wxMEdit](https://wxmedit.github.io/), to modify them. From there, one can simply type over the text to modify/translate it. Just don't forget to add the 00 byte to the end of the string!

### Examples
- `qplag extract stg6.dat stg6` (extracts all files from LAG packfile stg6.dat to bitmaps in folder stg6)
- `qplag extract stg5.dat stg5 --dds` (extracts all files from LAG packfile stg5.dat to DDS files in folder stg5)
- `qplag pack stg5 stg5_repack.dat --dds` (packs all DDS files from folder stg5 to LAG packfile stg5_repack.dat)
- `qplag pack stg6 stg6_repack.dat` (packs all BMP files from folder stg6 to LAG packfile stg6_repack.dat)
- `qpsound extract se.pak se` (extracts all files from sound packfile se.pak to WAV files in folder se)
- `qpsound pack se se_repack.pak` (packs all WAV files from folder se to sound packfile se_repack.pak)
- `qpcrypt decrypt stg2.dat stg2_decrypted.dat` (decrypts the contents of script file stg2.dat to stg2_decrypted.dat)
- `qpcrypt encrypt stg2_decrypted.dat stg2_recrypted.dat` (encrypts the contents of script file stg2_decrypted.dat to stg2_recrypted.dat)

Have fun modding/translating! :)