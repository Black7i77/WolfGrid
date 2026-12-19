# Components

The city, renderer, Linux monitor, controls, shaders and wolf symbol are part of WolfGrid. Third-party files retain their own licenses.

- Space Grotesk Bold and DM Mono Regular are distributed under the SIL Open Font License 1.1. See assets/Space-Grotesk-OFL.txt and assets/DM-Mono-OFL.txt.
- [stb_truetype and stb_image_write](https://github.com/nothings/stb) by Sean Barrett and contributors are used under their public domain option. Both license options appear in the source headers.
- [SDL2](https://github.com/libsdl-org/SDL) is used under the zlib license. The package includes the unmodified SDL 2.32.10 shared library from [pysdl2-dll 2.32.10](https://pypi.org/project/pysdl2-dll/2.32.10/) for manylinux x86-64. See assets/SDL-NOTICES.txt.
- [AppImage type-2 runtime](https://github.com/AppImage/type2-runtime/tree/fedfad5) is distributed with the executable. See assets/AppImage-LICENSE.txt for the runtime license and linked components. You can replace the runtime by rebuilding with package.sh.
- The x86-64 release uses Zig 0.13 as the C++ compiler driver, targets x86_64-linux-gnu.2.28 and links libc++ and the associated runtime components. See the license files in assets. Local source builds use the compiler selected in Makefile.
- OpenGL is provided by the host operating system. SDL2 is dynamically linked. To use another compatible SDL2, extract the package with --appimage-extract, replace lib/libSDL2-2.0.so.0 inside squashfs-root, then run squashfs-root/AppRun.

## Release inputs

| File | SHA-256 |
| --- | --- |
| runtime-x86_64 | 617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46 |
| libSDL2-2.0.so.0 | 0d7d4648b31ebabb8943d9cd5e72f15b74b5e0369c43dfa603202adf1aead69c |
