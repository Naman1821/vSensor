# vSensor — Minimal Linux Virtual Sensor Character Driver

A short, student-friendly Linux kernel character device driver that creates `/dev/v_sensor`. User space can write a string into the driver, read it back, and set a dummy sampling rate with `ioctl`.

## Files

| File | Purpose |
|------|---------|
| `sensor_driver.c` | Kernel module (character device) |
| `user_app.c` | User-space test program |
| `Makefile` | Builds the `.ko` module and `user_app` |

## Requirements

- Linux system with kernel headers matching your running kernel  
  (`sudo apt install build-essential linux-headers-$(uname -r)`)
- Root privileges to load/unload the module

> **Note:** `class_create()` uses the Linux 6.4+ single-argument API. On older kernels, change it to `class_create(THIS_MODULE, CLASS_NAME)`.

## Build & Run

```bash
# 1. Compile the kernel module and user app
make

# 2. Load the driver (creates /dev/v_sensor)
sudo insmod sensor_driver.ko

# 3. Allow non-root access to the device node
sudo chmod 666 /dev/v_sensor

# 4. Run the test application
./user_app

# 5. Inspect kernel logs
sudo dmesg | grep v_sensor

# 6. Unload the module and clean build artifacts
sudo rmmod sensor_driver
make clean
```

## Demo Output

Successful run on Ubuntu 24.04 (Lima VM):

![Demo: user_app + dmesg](assets/demo-output.png)

### Terminal (`./user_app`)

```text
[user_app] Opening /dev/v_sensor...
[user_app] Device opened (fd=3)
[user_app] Writing: "temp=23.5C"
[user_app] Wrote 10 bytes
[user_app] Reading back...
[user_app] Read 10 bytes: "temp=23.5C"
[user_app] Setting sampling rate to 500 Hz via ioctl...
[user_app] Sampling rate updated to 500 Hz
[user_app] Device closed. Done.
```

### Kernel logs (`dmesg`)

```text
v_sensor: loaded (major=235)
v_sensor: open
v_sensor: write (count=10)
v_sensor: read (len=10)
v_sensor: ioctl set rate=500
v_sensor: release
```

*(Timestamps and major number may differ on your machine.)*

## What You Learn

- Dynamic character device registration (`alloc_chrdev_region`, `cdev_add`, `class_create`, `device_create`)
- File operations: `open`, `release`, `read`, `write`
- Safe user ↔ kernel memory copies (`copy_to_user` / `copy_from_user`)
- Mutex locking for concurrent access
- Custom `ioctl` commands

## License

GPL (required for many kernel APIs used by this module).
