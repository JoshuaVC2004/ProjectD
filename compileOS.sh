# Joshua Nazaire - Project D
dd if=/dev/zero of=diskc.img bs=512 count=1000
nasm bootload.asm
dd if=bootload of=diskc.img bs=512 count=1 conv=notrunc
gcc -o loadfile loadfile.c
bcc -ansi -c -o kernel_c.o kernel.c
as86 kernel.asm -o kernel_asm.o
ld86 -o kernel -d kernel_c.o kernel_asm.o
./loadfile kernel
./loadfile message.txt
as86 -o userlib.o userlib.asm
bcc -ansi -c -o tstpr1.o tstpr1.c
ld86 -d -o tstpr1 tstpr1.o userlib.o
./loadfile tstpr1
bcc -ansi -c -o tstpr2.o tstpr2.c
ld86 -d -o tstpr2 tstpr2.o userlib.o
./loadfile tstpr2
bcc -ansi -c -o shell.o shell.c
ld86 -d -o shell shell.o userlib.o
./loadfile shell
