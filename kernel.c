/* kernel.c - Joshua Nazaire - Project D */

void putInMemory(int, int, char);
void printString(char*);
void printChar(char);
void readString(char*);
void readSector(char*, int);
void writeSector(char*, int);
void readFile(char*, char*, int*);
void deleteFile(char*);
void writeFile(char*, char*, int);
void handleInterrupt21(int, int, int, int);
void makeInterrupt21();
int interrupt(int, int, int, int, int);
void executeProgram(char*);
void launchProgram(int);
void terminate();

int main()
{
    makeInterrupt21();

    /* Step 4 test: uncomment, build, run "dir" and "type testmg", then comment out again
    interrupt(0x21, 8, "this is a test message", "testmg", 3);
    */

    interrupt(0x21, 4, "shell", 0, 0);
    while (1)
    {
    }
}

void terminate()
{
    char shellname[6];

    shellname[0] = 's';
    shellname[1] = 'h';
    shellname[2] = 'e';
    shellname[3] = 'l';
    shellname[4] = 'l';
    shellname[5] = '\0';
    executeProgram(shellname);
}

void executeProgram(char* name)
{
    char buffer[13312];
    int sectorsRead;
    int i;

    readFile(name, buffer, &sectorsRead);      /* load the file */

    if (sectorsRead == 0)
    {
        return;
    }

    for (i = 0; i < sectorsRead * 512; i++)    /* copy into segment 0x2000 */
    {
        putInMemory(0x2000, i, buffer[i]);
    }

    launchProgram(0x2000);                     /* never comes back */
}

void printChar(char c)
{
    interrupt(0x10, 0xe * 256 + c, 0, 0, 0);
}

void printString(char* chars)
{
    int i = 0;

    while (chars[i] != 0x0)
    {
        printChar(chars[i]);
        i++;
    }
}

void readString(char* buf)
{
    int i = 0;
    char c;

    while (1)
    {
        c = interrupt(0x16, 0, 0, 0, 0);

        if (c == 0xd)
        {
            break;
        }

        if (c == 0x8)
        {
            if (i > 0)
            {
                i--;
                printChar(0x8);
                printChar(' ');
                printChar(0x8);
            }
        }
        else if (i < 78)
        {
            buf[i] = c;
            i++;
            printChar(c);
        }
    }

    buf[i] = 0xa;
    buf[i + 1] = 0x0;
    printChar(0xd);
    printChar(0xa);
}

void readSector(char* buffer, int sector)
{
    int ax = 2 * 256 + 1;                      /* AH=2 (read), AL=1 sector */
    int cx = 0 * 256 + (sector + 1);
    int dx = 0 * 256 + 0x80;

    interrupt(0x13, ax, buffer, cx, dx);
}

/* Step 1: same BIOS call as readSector, but AH=3 */
void writeSector(char* buffer, int sector)
{
    int ax = 3 * 256 + 1;                      /* AH=3 (write), AL=1 sector */
    int cx = 0 * 256 + (sector + 1);
    int dx = 0 * 256 + 0x80;

    interrupt(0x13, ax, buffer, cx, dx);
}

void readFile(char* name, char* buffer, int* sectorsRead)
{
    char dir[512];
    int fileentry;
    int i;
    int match;
    int s;

    *sectorsRead = 0;
    readSector(dir, 2);                      /* load the directory */

    for (fileentry = 0; fileentry < 512; fileentry = fileentry + 32)
    {
        if (dir[fileentry] == 0)             /* free or deleted entry */
        {
            continue;
        }

        match = 1;                           /* compare the 6-letter name */
        for (i = 0; i < 6; i++)
        {
            if (name[i] != dir[fileentry + i])
            {
                match = 0;
                break;
            }
            if (name[i] == 0)
            {
                break;
            }
        }

        if (match == 1)
        {
            for (s = 6; s < 32; s++)         /* read each listed sector */
            {
                if (dir[fileentry + s] == 0)
                {
                    break;
                }
                readSector(buffer, dir[fileentry + s] & 0xFF);
                buffer = buffer + 512;
                *sectorsRead = *sectorsRead + 1;
            }
            return;
        }
    }
}

/* Step 3: free the file's sectors in the Map, then mark the entry deleted */
void deleteFile(char* filename)
{
    char dir[512];
    char map[512];
    int entry;
    int i;
    int match;
    int s;

    readSector(map, 1);                      /* 1. load Map and Directory */
    readSector(dir, 2);

    for (entry = 0; entry < 512; entry = entry + 32)
    {
        if (dir[entry] == 0)                 /* skip free entries */
        {
            continue;
        }

        match = 1;                           /* 2. look for the file name */
        for (i = 0; i < 6; i++)
        {
            if (filename[i] != dir[entry + i])
            {
                match = 0;
                break;
            }
            if (filename[i] == 0)
            {
                break;
            }
        }

        if (match == 1)
        {
            dir[entry] = 0;                  /* 3. first byte = '\0' */

            for (s = 6; s < 32; s++)         /* 4. free each sector in Map */
            {
                if (dir[entry + s] == 0)
                {
                    break;
                }
                map[dir[entry + s] & 0xFF] = 0;
            }

            writeSector(map, 1);             /* 5. write Map and Directory */
            writeSector(dir, 2);
            return;
        }
    }
}

/* Step 4: write a file to the disk */
void writeFile(char* buffer, char* filename, int numberOfSectors)
{
    char dir[512];
    char map[512];
    int entry;
    int i;
    int s;
    int sector;

    if (numberOfSectors > 26)                /* entry only has room for 26 */
    {
        return;
    }

    readSector(map, 1);                      /* 1. load Map and Directory */
    readSector(dir, 2);

    for (entry = 0; entry < 512; entry = entry + 32)   /* 2. free entry */
    {
        if (dir[entry] == 0)
        {
            break;
        }
    }
    if (entry == 512)                        /* directory is full */
    {
        return;
    }

    for (i = 0; i < 6; i++)                  /* 3. copy name, pad with 0 */
    {
        dir[entry + i] = 0;
    }
    for (i = 0; i < 6 && filename[i] != 0; i++)
    {
        dir[entry + i] = filename[i];
    }

    for (s = 0; s < numberOfSectors; s++)
    {
        for (sector = 3; sector < 256; sector++)       /* 4. free sector */
        {
            if (map[sector] == 0)
            {
                break;
            }
        }
        if (sector == 256)                   /* disk is full: nothing saved */
        {
            return;
        }

        map[sector] = 0xFF;                  /* 5. mark it used */
        dir[entry + 6 + s] = sector;         /* 6. record it in the entry */
        writeSector(buffer + s * 512, sector);         /* 7. write data */
    }

    for (i = 6 + numberOfSectors; i < 32; i++)         /* 8. zero the rest */
    {
        dir[entry + i] = 0;
    }

    writeSector(map, 1);                     /* 9. write Map and Directory */
    writeSector(dir, 2);
}

void handleInterrupt21(int ax, int bx, int cx, int dx)
{
    if (ax == 0)
    {
        printString((char*)bx);
    }
    else if (ax == 1)
    {
        readString((char*)bx);
    }
    else if (ax == 2)
    {
        readSector((char*)bx, cx);
    }
    else if (ax == 3)
    {
        readFile((char*)bx, (char*)cx, (int*)dx);
    }
    else if (ax == 4)
    {
        executeProgram((char*)bx);
    }
    else if (ax == 5)
    {
        terminate();
    }
    else if (ax == 6)
    {
        writeSector((char*)bx, cx);
    }
    else if (ax == 7)
    {
        deleteFile((char*)bx);
    }
    else if (ax == 8)
    {
        writeFile((char*)bx, (char*)cx, dx);
    }
    else
    {
        printString("Error: invalid interrupt 21 function\r\n");
    }
}
