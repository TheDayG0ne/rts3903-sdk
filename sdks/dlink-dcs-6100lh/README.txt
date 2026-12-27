Open Source Software Code Test Procedure

1, Preparation: 

A, Linux Version: ubuntu-16.04 or above (On the Ubuntu 18.04 x64 , you need to install mandatory packages by the commad as below : sudo apt-get install build-essential libncurses5-dev libc6:i386 git. Others please check by  https://buildroot.org/downloads/manual/manual.html#requirement)

2. Firmware Version: v1.x

3. Contents:
	Copy the file "DCS-8300LHV2_v1.x_GPLCode.tar.gz" to your operation system and put it in the folder "/opt".
	Untar Open Source Software "DCS-8300LHV2_v1.x_GPLCode.tar.gz".
	use command:
	# cd /opt
	# tar -zxvf DCS-8300LHV2_v1.x_GPLCodetar.gz

	If ok, there are the directories or files in the DCS-8300LHV2_v1.x_GPLCode folder.
	A, rts3903_sdk_v3.1.1: The directory tree of source code of the firmware.
	B, README.txt: Instructions about how to build the firmware.
	C, Software_License_List.pdf: Open Source Software Licenses list.
	E, LICENSE.txt: Open Source Software Licenses file.
                F, DCS8300LHV2-GPL-make.log

4. How to install the system?
   A, PLS install VMware Workstation on your PC, which is better to have 2G memory or over and 60G valid disk space.
   B, PLS install a proper version Linux OS in the VMware. It is better to choose the version ubuntu-16.04.6-desktop-amd64.

5. How to make?
  Note: It is necessary to login Linux system as a root user. 
  A, Set Linux compiling environment.
	a, Change /bin/sh to bash, PLS execute:
	  sudo dpkg-reconfigure dash
 	  Select ``No''
        b, Set environment variables.
	  export ARCH=mips
	  export CROSS_COMPILE=rsdk-linux-

  B, Build Firmware
        a, Build SDK 
	1. cd rts3903_sdk_v3.1.1
	2. run  ./launch.sh   and then choose "4) rts3904n_base_defconfig"
                    root@ubuntu:rts3903_sdk_v3.1.1# ./launch.sh 
                                                                        1) rts3903_base_defconfig
                                                                        2) rts3903n_base_defconfig
                                                                        3) rts3904_base_defconfig
                                                                        4) rts3904n_base_defconfig
                                                                        Type a number or 'q' to quit: 4
               3. After the SDK configuration is complete, a new directory call "out" is generated
                   cd out/rts3904n_base
        b, Command: 
           1. make menuconfig
                     using "->" key to choose the "Exit" (Note: Don's change any options.) 
           2. cp ../../DCS8300LHV2/* ./  -rf
           3. make
           4. make pack
                     If there is no error with operation above, the firmware image will be found in the folder rts3903_sdk_v3.1.1/out/rts3904n_base/images

6. How to upgrade firmware?
  A, Copy the file "DCS8300LHV2Ax_FW1XXBXX_SD.bin" into the root directory of a SD card .
  B, Insert the SD card into the device, and then reboot it.
  C, When the device's LED blinks red, PLS turn off power and remove the SD card.
