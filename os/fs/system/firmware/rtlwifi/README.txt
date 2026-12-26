RealOS firmware files

rtlwifi/rtl8192cfw.bin  - Realtek RTL8192CE/8188CE firmware (16192 bytes)
rtlwifi/rtl8192cfwU.bin - Realtek RTL8192C single-stream firmware (14818 bytes)

Source: linux-firmware (git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git).
These files are redistributed under the Realtek firmware license in that tree.

ROS loads these files into RAM and checks the Realtek header only.
ROS does NOT upload firmware to any card yet, and does NOT scan or connect.
