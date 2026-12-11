/* shell.c - Joshua Nazaire - Project D */

int syscall(int, int, int, int);
int same(char*, char*);
void getWord(char*, int, char*, int);
int findFile(char*, char*);
void printNumber(int);
void doType(char*, char*);
void doExec(char*, char*);
void doDir(char*);
void doDel(char*, char*);
void doCopy(char*, char*, char*);
void doCreate(char*, char*);

int main()
{
    char line[80];
    char cmd[8];
    char arg1[7];
    char arg2[7];
    char buffer[13312];        /* shared work area: file data / dir sector */

    while (1)
    {
        syscall(0, "SHELL> ", 0, 0);
        syscall(1, line, 0, 0);

        getWord(line, 0, cmd, 7);
        getWord(line, 1, arg1, 6);
        getWord(line, 2, arg2, 6);

        if (cmd[0] == 0)
        {
            /* empty line: just show the prompt again */
        }
        else if (same(cmd, "type"))
        {
            doType(arg1, buffer);
        }
        else if (same(cmd, "exec"))
        {
            doExec(arg1, buffer);
        }
        else if (same(cmd, "dir"))
        {
            doDir(buffer);
        }
        else if (same(cmd, "del"))
        {
            doDel(arg1, buffer);
        }
        else if (same(cmd, "copy"))
        {
            doCopy(arg1, arg2, buffer);
        }
        else if (same(cmd, "create"))
        {
            doCreate(arg1, buffer);
        }
        else
        {
            syscall(0, "Bad Command!\r\n", 0, 0);
        }
    }
}

/* returns 1 if the two strings are identical, otherwise 0 */
int same(char* a, char* b)
{
    int i = 0;

    while (a[i] != 0 && a[i] == b[i])
    {
        i++;
    }
    return a[i] == b[i];
}

/* copies word number wordNum (0 = the command) of line into out,
   keeping at most max characters */
void getWord(char* line, int wordNum, char* out, int max)
{
    int i = 0;
    int w = 0;
    int n = 0;

    out[0] = 0;

    while (1)
    {
        while (line[i] == ' ')
        {
            i++;
        }
        if (line[i] == 0 || line[i] == 0xa)
        {
            return;
        }
        if (w == wordNum)
        {
            break;
        }
        while (line[i] != ' ' && line[i] != 0 && line[i] != 0xa)
        {
            i++;
        }
        w++;
    }

    while (n < max && line[i] != ' ' && line[i] != 0 && line[i] != 0xa)
    {
        out[n] = line[i];
        n++;
        i++;
    }
    out[n] = 0;
}

/* loads the directory into sector (512 bytes) and returns the byte offset
   of the entry named name, or -1 if there is no such file */
int findFile(char* name, char* sector)
{
    int entry;
    int i;
    int match;

    syscall(2, sector, 2, 0);

    for (entry = 0; entry < 512; entry = entry + 32)
    {
        if (sector[entry] == 0)
        {
            continue;
        }

        match = 1;
        for (i = 0; i < 6; i++)
        {
            if (name[i] != sector[entry + i])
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
            return entry;
        }
    }
    return -1;
}

void printNumber(int n)
{
    char out[2];
    int tens = 0;

    /* counts are small (0-26), so avoid / and % (no library to link) */
    while (n >= 10)
    {
        n = n - 10;
        tens++;
    }
    out[1] = 0;
    if (tens > 0)
    {
        out[0] = '0' + tens;
        syscall(0, out, 0, 0);
    }
    out[0] = '0' + n;
    syscall(0, out, 0, 0);
}

void doType(char* name, char* buffer)
{
    int sectorsRead;

    if (name[0] == 0)
    {
        syscall(0, "Usage: type filename\r\n", 0, 0);
        return;
    }

    syscall(3, name, buffer, &sectorsRead);
    if (sectorsRead > 0)
    {
        syscall(0, buffer, 0, 0);
    }
    else
    {
        syscall(0, "File not found\r\n", 0, 0);
    }
}

void doExec(char* name, char* buffer)
{
    int sectorsRead;

    if (name[0] == 0)
    {
        syscall(0, "Usage: exec filename\r\n", 0, 0);
        return;
    }

    syscall(3, name, buffer, &sectorsRead);
    if (sectorsRead > 0)
    {
        syscall(4, name, 0, 0);
    }
    else
    {
        syscall(0, "Program not found\r\n", 0, 0);
    }
}

/* Step 2: list every file whose first name byte is not 0, with its size */
void doDir(char* sector)
{
    int entry;
    int j;
    int count;
    char name[7];

    syscall(2, sector, 2, 0);

    for (entry = 0; entry < 512; entry = entry + 32)
    {
        if (sector[entry] != 0)
        {
            for (j = 0; j < 6 && sector[entry + j] != 0; j++)
            {
                name[j] = sector[entry + j];
            }
            name[j] = 0;
            syscall(0, name, 0, 0);

            for (; j < 8; j++)               /* line up the size column */
            {
                syscall(0, " ", 0, 0);
            }

            count = 0;
            for (j = 6; j < 32; j++)
            {
                if (sector[entry + j] != 0)
                {
                    count++;
                }
            }
            printNumber(count);
            syscall(0, " sectors\r\n", 0, 0);
        }
    }
}

/* Step 3 */
void doDel(char* name, char* sector)
{
    if (name[0] == 0)
    {
        syscall(0, "Usage: del filename\r\n", 0, 0);
        return;
    }
    if (findFile(name, sector) < 0)
    {
        syscall(0, "File not found\r\n", 0, 0);
        return;
    }
    syscall(7, name, 0, 0);
}

/* Step 5: uses only readFile (3) and writeFile (8) */
void doCopy(char* src, char* dest, char* buffer)
{
    int sectorsRead;

    if (src[0] == 0 || dest[0] == 0)
    {
        syscall(0, "Usage: copy filename1 filename2\r\n", 0, 0);
        return;
    }
    if (findFile(src, buffer) < 0)
    {
        syscall(0, "File not found\r\n", 0, 0);
        return;
    }
    if (findFile(dest, buffer) >= 0)
    {
        syscall(0, "Destination file already exists\r\n", 0, 0);
        return;
    }

    syscall(3, src, buffer, &sectorsRead);
    syscall(8, buffer, dest, sectorsRead);

    if (findFile(dest, buffer) < 0)
    {
        syscall(0, "Copy failed: disk or directory full\r\n", 0, 0);
    }
}

/* Step 6: read lines until an empty line, then write them to a file */
void doCreate(char* name, char* buffer)
{
    char line[80];
    int len = 0;
    int i;
    int sectors;

    if (name[0] == 0)
    {
        syscall(0, "Usage: create filename\r\n", 0, 0);
        return;
    }
    if (findFile(name, buffer) >= 0)
    {
        syscall(0, "File already exists\r\n", 0, 0);
        return;
    }

    while (1)
    {
        syscall(0, "> ", 0, 0);
        syscall(1, line, 0, 0);

        if (line[0] == 0xa)                  /* empty line ends the file */
        {
            break;
        }
        if (len + 80 > 13311)                /* no room for another line */
        {
            syscall(0, "File is full\r\n", 0, 0);
            break;
        }

        for (i = 0; line[i] != 0xa && line[i] != 0; i++)
        {
            buffer[len] = line[i];
            len++;
        }
        buffer[len] = 0xd;                   /* CR+LF so type prints neatly */
        len++;
        buffer[len] = 0xa;
        len++;
    }

    sectors = 1;                             /* whole sectors, room for a 0 */
    while (sectors * 512 < len + 1)
    {
        sectors++;
    }
    for (i = len; i < sectors * 512; i++)
    {
        buffer[i] = 0;
    }

    syscall(8, buffer, name, sectors);

    if (findFile(name, buffer) < 0)
    {
        syscall(0, "Create failed: disk or directory full\r\n", 0, 0);
    }
}
