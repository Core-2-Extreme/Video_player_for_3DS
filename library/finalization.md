# Finalization

It works on PureOS 11, it should also work on other GNU/Linux based machines. \
As of this writing, we are using `devkitARM r68-1`.

* **⚠️Install [devkitPro](_devkitpro_install.md) first.⚠️**

## Copy libraries
After building/downloading libraries, copy these files:
```
/opt/devkitpro/extra_lib/lib/*
/opt/devkitpro/extra_lib/include/*
```

to:

```
{project_folder}/library/lib/
{project_folder}/library/include/
```

To build this project, you only need `.a` files for binaries, so
```
cp -r /opt/devkitpro/extra_lib/lib/*.a {project_folder}/library/lib/ && cp -r /opt/devkitpro/extra_lib/include/* {project_folder}/library/include/
```
is enough.

Congratulations, you've done it!!!!! \
Go back to [README](../README.md#build).
