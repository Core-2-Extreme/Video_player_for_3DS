# Build a curl library for 3DS

It works on PureOS 11, it should also work on other GNU/Linux based machines. \
As of this writing, we are using `devkitARM r68-1`.

* **⚠️Install [devkitPro](_devkitpro_install.md) first.⚠️**
* Note: This step is optional.
	* You may need to do this when:
		* You want to make a change to the library or
		* You want to change build config such as optimization and debug flag or
		* You want to use a different revision of `devkitARM` as stated above

## All-in-one command
If you've done it before or experienced user, then just use this all-in-one command (and make an adjustment if needed such as -j value). \
If you want to know in detail, continue to the next section for step-by-step instructions.
```
git clone -b 3ds https://github.com/Core-2-Extreme/curl_for_3DS && cd curl_for_3DS && git reset --hard d5c3a403762ce06330adecae6a14483357415fc8 && autoreconf -fi && ./configure --host=arm-none-eabi CC=/opt/devkitpro/devkitARM/bin/arm-none-eabi-gcc --prefix=/opt/devkitpro/extra_lib CFLAGS="-march=armv6k -mfloat-abi=hard -mtune=mpcore -mtp=cp15 -Os -ffunction-sections -fdata-sections" CPPFLAGS="-I/opt/devkitpro/extra_lib/include" LDFLAGS="-mfloat-abi=hard -L/opt/devkitpro/extra_lib/lib -specs=3dsx.specs -lctru" LIBS="-lctru" --disable-debug --disable-verbose --disable-shared --enable-static --enable-http --enable-ftp --enable-websockets --disable-threaded-resolver --disable-docs --without-zstd --enable-file --enable-proxy --disable-ldap --disable-ldaps --disable-rtsp --disable-dict --disable-telnet --disable-tftp --disable-pop3 --disable-imap --disable-smb --disable-smtp --disable-gopher --disable-mqtt --disable-manual --disable-ipv6 --disable-unix-sockets --with-openssl --with-nghttp2 --without-zlib --without-libpsl && make -j 8 && sudo make install && cd ../ && echo Success.
```

## Clone and set up source code to specific version (commit)
Used commit: `Added marker for modifications` (`d5c3a403762ce06330adecae6a14483357415fc8`).
```
git clone -b 3ds https://github.com/Core-2-Extreme/curl_for_3DS && cd curl_for_3DS && git reset --hard d5c3a403762ce06330adecae6a14483357415fc8
```

## Configure
Note: You may need to install autoconf and libtool (`sudo apt install autoconf libtool`) if you haven't installed them.
```
autoreconf -fi && ./configure --host=arm-none-eabi CC=/opt/devkitpro/devkitARM/bin/arm-none-eabi-gcc --prefix=/opt/devkitpro/extra_lib CFLAGS="-march=armv6k -mfloat-abi=hard -mtune=mpcore -mtp=cp15 -Os -ffunction-sections -fdata-sections" CPPFLAGS="-I/opt/devkitpro/extra_lib/include" LDFLAGS="-mfloat-abi=hard -L/opt/devkitpro/extra_lib/lib -specs=3dsx.specs -lctru" LIBS="-lctru" --disable-debug --disable-verbose --disable-shared --enable-static --enable-http --enable-ftp --enable-websockets --disable-threaded-resolver --disable-docs --without-zstd --enable-file --enable-proxy --disable-ldap --disable-ldaps --disable-rtsp --disable-dict --disable-telnet --disable-tftp --disable-pop3 --disable-imap --disable-smb --disable-smtp --disable-gopher --disable-mqtt --disable-manual --disable-ipv6 --disable-unix-sockets --with-openssl --with-nghttp2 --without-zlib --without-libpsl
```

## Build and install
```
make -j 8 && sudo make install
```

## Go to parent directory
```
cd ../
```

Then, continue to: [build x264](x264_build.md)
