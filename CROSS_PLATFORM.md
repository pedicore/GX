# GX cross-platform build

Linux Mint / Ubuntu:

```sh
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-webengine-dev qt6-webchannel-dev libssl-dev libsqlite3-dev
cmake -S . -B build-native -G Ninja
cmake --build build-native --parallel 2
ctest --test-dir build-native --output-on-failure
./build-native/GX
```

Windows: use Qt6 Widgets, SQLite3 and the Microsoft WebView2 SDK; configure with `-DWEBVIEW2_SDK_INCLUDE=path/to/sdk/build/native/include`. Deploy WebView2Loader.dll and Qt runtime DLLs; WebView2 Runtime is required. Existing Windows backend retained. MXE linking may require additional WebView2 IID definitions.

Validation: original five encryption checks passed with OpenSSL; SQLiteTest compiled. Full Qt build and GUI runtime not verified because Qt6 is absent in the editing environment. Windows build and cross-platform ciphertext interoperability not tested. The original embedded bridge demo is retained; frontend dashboard integration was not added. MainWindow.cpp remains outside the original build targets.
