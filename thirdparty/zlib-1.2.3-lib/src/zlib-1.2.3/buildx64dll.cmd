# Á´½Ó³ÉDLL
gcc -shared -o zlib_mingw64_11.1.0_x64.dll adler32.o compress.o crc32.o deflate.o gzio.o infback.o inffast.o inflate.o inftrees.o trees.o uncompr.o zutil.o -Wl,--out-implib,libz.dll.a