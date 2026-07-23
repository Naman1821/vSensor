/*
 * sensor_driver.c — Minimal Virtual Sensor character device driver
 *
 * Creates /dev/v_sensor so user-space can write/read a small buffer
 * and set a dummy "sampling rate" via ioctl.
 */
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>

#define DEVICE_NAME "v_sensor"
#define CLASS_NAME  "v_sensor"
#define BUF_SIZE    256
#define IOCTL_SET_RATE _IOW('s', 1, int)  /* userspace writes an int rate */

static dev_t          dev_num;
static struct cdev    v_cdev;
static struct class  *v_class;
static struct device *v_device;
static char           data_buf[BUF_SIZE]; /* shared sensor data buffer */
static size_t         data_len;
static int            sample_rate = 100;  /* dummy configurable parameter */
static DEFINE_MUTEX(v_mutex);             /* protects buffer + rate */

static int v_open(struct inode *inode, struct file *file)
{
	pr_info("v_sensor: open\n");
	return 0;
}

static int v_release(struct inode *inode, struct file *file)
{
	pr_info("v_sensor: release\n");
	return 0;
}

static ssize_t v_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	ssize_t ret;

	/* Mutex: two processes must not read/write the buffer at once */
	if (mutex_lock_interruptible(&v_mutex))
		return -ERESTARTSYS;

	pr_info("v_sensor: read (len=%zu)\n", data_len);

	if (*ppos >= data_len) {
		mutex_unlock(&v_mutex);
		return 0; /* EOF */
	}
	if (count > data_len - *ppos)
		count = data_len - *ppos;

	/* Kernel memory cannot be accessed directly by user apps —
	 * copy_to_user safely transfers data across that boundary. */
	if (copy_to_user(buf, data_buf + *ppos, count)) {
		mutex_unlock(&v_mutex);
		return -EFAULT;
	}

	*ppos += count;
	ret = count;
	mutex_unlock(&v_mutex);
	return ret;
}

static ssize_t v_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
	if (mutex_lock_interruptible(&v_mutex))
		return -ERESTARTSYS;

	pr_info("v_sensor: write (count=%zu)\n", count);

	if (count > BUF_SIZE - 1)
		count = BUF_SIZE - 1;

	/* copy_from_user: pull bytes from userspace into kernel buffer */
	if (copy_from_user(data_buf, buf, count)) {
		mutex_unlock(&v_mutex);
		return -EFAULT;
	}

	data_buf[count] = '\0';
	data_len = count;
	*ppos = 0;
	mutex_unlock(&v_mutex);
	return count;
}

static long v_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int rate;

	if (mutex_lock_interruptible(&v_mutex))
		return -ERESTARTSYS;

	switch (cmd) {
	case IOCTL_SET_RATE:
		if (copy_from_user(&rate, (int __user *)arg, sizeof(rate))) {
			mutex_unlock(&v_mutex);
			return -EFAULT;
		}
		if (rate <= 0) {
			mutex_unlock(&v_mutex);
			return -EINVAL;
		}
		sample_rate = rate;
		pr_info("v_sensor: ioctl set rate=%d\n", sample_rate);
		break;
	default:
		mutex_unlock(&v_mutex);
		return -ENOTTY;
	}

	mutex_unlock(&v_mutex);
	return 0;
}

static const struct file_operations fops = {
	.owner          = THIS_MODULE,
	.open           = v_open,
	.release        = v_release,
	.read           = v_read,
	.write          = v_write,
	.unlocked_ioctl = v_ioctl,
};

static int __init v_init(void)
{
	int ret;

	/* Ask the kernel for a free major number at runtime */
	ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
	if (ret < 0)
		return ret;

	cdev_init(&v_cdev, &fops);
	ret = cdev_add(&v_cdev, dev_num, 1);
	if (ret < 0)
		goto err_cdev;

	/* class + device_create auto-create /dev/v_sensor via udev */
	v_class = class_create(CLASS_NAME);
	if (IS_ERR(v_class)) {
		ret = PTR_ERR(v_class);
		goto err_class;
	}

	v_device = device_create(v_class, NULL, dev_num, NULL, DEVICE_NAME);
	if (IS_ERR(v_device)) {
		ret = PTR_ERR(v_device);
		goto err_device;
	}

	pr_info("v_sensor: loaded (major=%d)\n", MAJOR(dev_num));
	return 0;

err_device:
	class_destroy(v_class);
err_class:
	cdev_del(&v_cdev);
err_cdev:
	unregister_chrdev_region(dev_num, 1);
	return ret;
}

static void __exit v_exit(void)
{
	device_destroy(v_class, dev_num);
	class_destroy(v_class);
	cdev_del(&v_cdev);
	unregister_chrdev_region(dev_num, 1);
	pr_info("v_sensor: unloaded\n");
}

module_init(v_init);
module_exit(v_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Naman Chawla");
MODULE_DESCRIPTION("Minimal virtual sensor character device");
