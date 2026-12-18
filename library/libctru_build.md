# Build a custom libctru library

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
git clone -b 3ds https://github.com/Core-2-Extreme/libctru_custom && cd libctru_custom && git reset --hard dc2ae00d62cf5d6f430f153779511ce1e309e89a && cd libctru && make -j 8 && sudo -E make install && cd ../../ && echo Success.
```

## Clone and set up source code to specific version (commit)
Used commit: `Merge branch 'master' into 3ds` (`dc2ae00d62cf5d6f430f153779511ce1e309e89a`).
```
git clone -b 3ds https://github.com/Core-2-Extreme/libctru_custom && cd libctru_custom && git reset --hard dc2ae00d62cf5d6f430f153779511ce1e309e89a
```

## Configure
```
echo No configurations are needed, continue to the next step. \(It is a good idea to check the command before copypasta everything.\)
```

## Build and install
```
cd libctru && make -j 8 && sudo -E make install
```

## Go to parent directory
```
cd ../../
```

Then, continue to: [build citro3d](citro3d_build.md)
