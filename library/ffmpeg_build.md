# Build an ffmpeg library for 3DS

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
git clone -b 3ds https://github.com/Core-2-Extreme/FFmpeg_for_3DS && cd FFmpeg_for_3DS && git reset --hard 8eb7f1d08ef8502e87c9a561ab6a26c564319be5 && PKG_CONFIG_PATH=/opt/devkitpro/extra_lib/lib/pkgconfig ./configure --enable-cross-compile --cross-prefix=/opt/devkitpro/devkitARM/bin/arm-none-eabi- --prefix=/opt/devkitpro/extra_lib --pkg-config=pkg-config --cpu=armv6k --arch=arm --target-os=linux --extra-cflags="-march=armv6k -mfloat-abi=hard -mtune=mpcore -mtp=cp15 -Wno-error=incompatible-pointer-types -ffunction-sections -fdata-sections -I/opt/devkitpro/extra_lib/include" --extra-ldflags="-mfloat-abi=hard -L/opt/devkitpro/extra_lib/lib -specs=3dsx.specs" --extra-libs="-lctru" --enable-optimizations --disable-filters --disable-devices --disable-bsfs --disable-parsers --disable-hwaccels --disable-debug --disable-stripping --disable-programs --disable-avdevice --disable-avfilter --disable-decoders --disable-demuxers --disable-encoders --disable-muxers --disable-asm --disable-protocols --disable-txtpages --disable-podpages --disable-manpages --disable-htmlpages --disable-doc --enable-inline-asm --enable-vfp --enable-armv5te --enable-armv6 --enable-decoder="aac,ac3,anull,dvdsub,flac,h261,h262,h263,h264,hevc,jpeg,jpeg2000,libdav1d,mjpeg,movtext,mp1,mp2,mp3,mpeg1video,mpeg2video,mpeg4,msmpeg4*,opus,*pcm*,pgssub,sbc,subrip,subviewer*,theora,vnull,vorbis,vp9,vvc,webp,webvtt" --enable-demuxer="aac,ac3,avi,h261,h262,h263,h264,hevc,m4v,matroska,mjpeg,mjpeg_2000,mov,mp3,mpegvideo,mpjpeg,ogg,*pcm*,sbc,srt,subviewer*,sup,vp8,vp9,vvc,wav,webvtt" --enable-encoder="aac,ac3,anull,libmp3lame,libx264,mjpeg,mp2,mpeg2video,mpeg4,vnull" --enable-muxer="ac3,mp2,mp3,mp4" --enable-protocol="file,libcurl" --enable-libx264 --enable-libmp3lame --enable-libdav1d --enable-libcurl --enable-gpl --enable-version3 --enable-pthreads && make -j 8 && sudo make install && cd ../ && echo Success.
```

## Clone and set up source code to specific version (commit)
Used commit: `Suppressed warnings` (`8eb7f1d08ef8502e87c9a561ab6a26c564319be5`).
```
git clone -b 3ds https://github.com/Core-2-Extreme/FFmpeg_for_3DS && cd FFmpeg_for_3DS && git reset --hard 8eb7f1d08ef8502e87c9a561ab6a26c564319be5
```

## Configure
```
PKG_CONFIG_PATH=/opt/devkitpro/extra_lib/lib/pkgconfig ./configure --enable-cross-compile --cross-prefix=/opt/devkitpro/devkitARM/bin/arm-none-eabi- --prefix=/opt/devkitpro/extra_lib --pkg-config=pkg-config --cpu=armv6k --arch=arm --target-os=linux --extra-cflags="-march=armv6k -mfloat-abi=hard -mtune=mpcore -mtp=cp15 -Wno-error=incompatible-pointer-types -ffunction-sections -fdata-sections -I/opt/devkitpro/extra_lib/include" --extra-ldflags="-mfloat-abi=hard -L/opt/devkitpro/extra_lib/lib -specs=3dsx.specs" --extra-libs="-lctru" --enable-optimizations --disable-filters --disable-devices --disable-bsfs --disable-parsers --disable-hwaccels --disable-debug --disable-stripping --disable-programs --disable-avdevice --disable-avfilter --disable-decoders --disable-demuxers --disable-encoders --disable-muxers --disable-asm --disable-protocols --disable-txtpages --disable-podpages --disable-manpages --disable-htmlpages --disable-doc --enable-inline-asm --enable-vfp --enable-armv5te --enable-armv6 --enable-decoder="aac,ac3,anull,dvdsub,flac,h261,h262,h263,h264,hevc,jpeg,jpeg2000,libdav1d,mjpeg,movtext,mp1,mp2,mp3,mpeg1video,mpeg2video,mpeg4,msmpeg4*,opus,*pcm*,pgssub,sbc,subrip,subviewer*,theora,vnull,vorbis,vp9,vvc,webp,webvtt" --enable-demuxer="aac,ac3,avi,h261,h262,h263,h264,hevc,m4v,matroska,mjpeg,mjpeg_2000,mov,mp3,mpegvideo,mpjpeg,ogg,*pcm*,sbc,srt,subviewer*,sup,vp8,vp9,vvc,wav,webvtt" --enable-encoder="aac,ac3,anull,libmp3lame,libx264,mjpeg,mp2,mpeg2video,mpeg4,vnull" --enable-muxer="ac3,mp2,mp3,mp4" --enable-protocol="file,libcurl" --enable-libx264 --enable-libmp3lame --enable-libdav1d --enable-libcurl --enable-gpl --enable-version3 --enable-pthreads
```

## Build and install
```
make -j 8 && sudo make install
```

## Go to parent directory
```
cd ../
```

Then, continue to: [download stb](stb.md)
