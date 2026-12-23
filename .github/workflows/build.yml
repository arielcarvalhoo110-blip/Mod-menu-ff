name: Build libmodmenu

on:
  push:
  workflow_dispatch:

jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - name: Checkout
        uses: actions/checkout@v4

      - name: Setup NDK
        uses: nttld/setup-ndk@v1
        with:
          ndk-version: r26b

      - name: Clone Dobby
        run: git clone --depth 1 https://github.com/jmpews/Dobby.git dobby

      - name: Configure CMake
        run: |
          cmake -B build \
            -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
            -DANDROID_ABI=arm64-v8a \
            -DANDROID_PLATFORM=android-26

      - name: Build
        run: cmake --build build

      - name: Upload .so
        uses: actions/upload-artifact@v4
        with:
          name: libmodmenu
          path: build/libmodmenu.so
