# Build an openssl library for 3DS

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
git clone -b 3ds https://github.com/Core-2-Extreme/openssl_for_3DS && cd openssl_for_3DS && git reset --hard 429f26987a8c901f443543895c6d2dce44c89f88 && ./Configure horizon --prefix=/opt/devkitpro/extra_lib --release --with-rand-seed=none --api=4.0.0 no-deprecated no-apps no-docs no-shared no-tests no-threads no-nextprotoneg no-srtp no-multiblock no-cms no-http no-dso no-module no-thread-pool no-ssl-trace no-uplink no-ui-console no-dgram no-psk no-ct no-cmp no-ocsp no-ts no-rfc3779 no-srp no-sock no-err no-filenames no-legacy no-aria no-bf no-blake2 no-camellia no-cast no-cmac no-des no-dsa no-ec2m no-idea no-ikev2kdf no-kbkdf no-krb5kdf no-kt no-md2 no-md4 no-mdc2 no-ocb no-pvkkdf no-rc2 no-rc4 no-rc5 no-rmd160 no-scrypt no-seed no-siphash no-siv no-turboshake no-x942kdf no-x963kdf no-whirlpool no-sskdf no-sshkdf no-srtpkdf no-snmpkdf no-sm4 no-hmac-drbg-kdf && make -j 8 && sudo make install && cd ../ && echo Success.
```

## Clone and set up source code to specific version (commit)
Used commit: `Optimized for size` (`429f26987a8c901f443543895c6d2dce44c89f88`).
```
git clone -b 3ds https://github.com/Core-2-Extreme/openssl_for_3DS && cd openssl_for_3DS && git reset --hard 429f26987a8c901f443543895c6d2dce44c89f88
```

## Configure
```
./Configure horizon --prefix=/opt/devkitpro/extra_lib --release --with-rand-seed=none --api=4.0.0 no-deprecated no-apps no-docs no-shared no-tests no-threads no-nextprotoneg no-srtp no-multiblock no-cms no-http no-dso no-module no-thread-pool no-ssl-trace no-uplink no-ui-console no-dgram no-psk no-ct no-cmp no-ocsp no-ts no-rfc3779 no-srp no-sock no-err no-filenames no-legacy no-aria no-bf no-blake2 no-camellia no-cast no-cmac no-des no-dsa no-ec2m no-idea no-ikev2kdf no-kbkdf no-krb5kdf no-kt no-md2 no-md4 no-mdc2 no-ocb no-pvkkdf no-rc2 no-rc4 no-rc5 no-rmd160 no-scrypt no-seed no-siphash no-siv no-turboshake no-x942kdf no-x963kdf no-whirlpool no-sskdf no-sshkdf no-srtpkdf no-snmpkdf no-sm4 no-hmac-drbg-kdf
```

## Build and install
```
make -j 8 && sudo make install
```

## Go to parent directory
```
cd ../
```

Then, continue to: [build nghttp2](nghttp2_build.md)
