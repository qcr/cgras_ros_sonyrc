# CGRAS A7R III SLR Camera Node

![QUT REF Collection](https://badgen.net/badge/collections/QUT%20REF-RAS?icon=github) 

## Setup the Sony Remote Camera SDK

- The **Sony Remote Camera SDK** can be found at: (https://support.d-imaging.sony.co.jp/app/sdk/en/index.html), for a range of different operating systems. 
- This codebase has been tested with **Sony Remote Camera SDK** version **v1.12.00**. 
- In addition, this codebase requires the **Sony Remote Camera SDK** to be staged in the *Sony_Remote_SDK_v1_12* subdirectory. 
- The **README.md** file for the **Sony Remote Camera SDK** has been retained in the *Sony_Remote_SDK_v1_12* subdirectory, giving instructions for a correct staging and building of the SDK.

## Configure USB Memory
This configuration is for Ubuntu, and taken from the Sony Remote Camera SDK API Reference:

Open `/etc/default/grub` with a text editor.

Change “*quiet splash*” to the command below:

Before:

	GRUB_CMDLINE_LINUX_DEFAULT="quiet splash"

After:

	GRUB_CMDLINE_LINUX_DEFAULT="quiet splash usbcore.usbfs_memory_mb=150"

Save & Close the file and update grub.

	sudo update-grub
	
Reboot and make sure that “150” is written in the configuration file.

	cat /sys/module/usbcore/parameters/usbfs_memory_mb
	150

