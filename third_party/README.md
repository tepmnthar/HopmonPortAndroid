# Bundled dependencies

Both supported platforms build offline with the installed toolchains. The game ZIP is supplied separately by the player.

- [SDL 3.4.12](https://github.com/libsdl-org/SDL/tree/release-3.4.12) is stored as a source-only tarball. This is a project-specific subset of the release. It includes the Windows and Android backends, shared sources, CMake files, headers, notices and Android Java glue. Unrelated backends, IDE projects, samples, test programs and build outputs are omitted. The files were compared across two local 3.4.12 trees. CMake verifies the archive's SHA-256 before extracting it into the build directory. The digest identifies this subset only.
- [miniz 3.0.2](https://github.com/richgel999/miniz/tree/3.0.2) supplies the ZIP reader in miniz/miniz.c and miniz/miniz.h.
- [Play! virtual control adaptations](../android/PLAY.md) are in the Android application sources.

## Third-party notices

The distributable texts are maintained in [licenses/raw](licenses/raw). Windows combines the SDL, SDL components, HIDAPI, yuv2rgb and miniz notices into THIRD-PARTY-NOTICES.txt. Android packages those same texts plus the Play! and LLVM libc++ notices for the Credits screen. Original source headers and upstream archive notices are preserved. These texts apply to their respective components.

When updating SDL, keep the Java and native sources together in one archive with CMakeLists.txt at the root. Review component notices, update the pinned filename and digest in CMakeLists.txt, then rebuild and test both platforms.
