#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/delay.h>
#include <linux/ioctl.h>
#include <linux/kthread.h>
#include <linux/sched.h>

#include "ssd1306_helper.h"

/*================================================================
						DRIVER DATA
=================================================================*/
#define SSD1306_NAME		  "ssd1306_dhr_dev"
#define SSD1306_CLASS_NAME    "ssd1306_class"
#define SSD1306_DEVICE_NAME   "ssd1306_device"

struct ssd1306_driver_t
{
    struct i2c_client   *ssd_client;
    dev_t 				dev_num;
    struct 				cdev cdev;
    struct class 		*class;
    struct device 		*device;
};

static struct ssd1306_driver_t ssd1306_dev;
/*================================================================
						IOCTLS
=================================================================*/
#define MY_IOC_MAGIC 				's'
#define IOCTL_SET_VALUE             _IOW(MY_IOC_MAGIC, 1, shape_type_t)
#define IOCTL_GET_VALUE             _IOR(MY_IOC_MAGIC, 2, shape_type_t)

static shape_type_t shape_type;
static struct task_struct *ssd1306_handle = NULL;
static wait_queue_head_t event_queue;
static int condition = 0;
/*================================================================
						HELPER FUCNTIONS
=================================================================*/
static void deinit_device(struct ssd1306_driver_t *ssd1306_driver)
{
	pr_info(" In deinit_device \n");
	if(ssd1306_handle!= NULL)
	{
		kthread_stop(ssd1306_handle);
		condition = 1;
	    wake_up(&event_queue);
	}

	cdev_del(&ssd1306_driver->cdev);
	device_destroy(ssd1306_driver->class, ssd1306_driver->dev_num);
	class_destroy(ssd1306_driver->class);
	unregister_chrdev_region(ssd1306_driver->dev_num, 1);
}

int ssd1306_thread_fn(void *args)
{

	pr_info("In Thread \n");
	
	ssd1306_Init_Seq();
	clearDisplay();

    while(!kthread_should_stop())
    {
    	wait_event(event_queue, condition);
    	condition = 0;
    	switch(shape_type.gui_type)
    	{
    		case BLANK_CIRCLE:
			{
				pr_info("In BLANK_CIRCLE\n");
			}
			break;

			case FILLED_CIRCLE:
			{
				pr_info("In FILLED_CIRCLE\n");
			}
			break;

			case BLANK_RECTANGLE:
			{
				pr_info("In BLANK_RECTANGLE\n");
			}
			break;

			case FILLED_RECTANGLE:
			{
				pr_info("In FILLED_RECTANGLE\n");
			}
			break;

			case TEXT:
			{
				pr_info("In TEXT\n");
				pr_info("Text Size = %d", shape_type.shape.text.buf_size);
				pr_info("Text = %s", shape_type.shape.text.buffer);
				print_Text(&shape_type);
			}
			break;

			case LOGO:
			{
				pr_info("In LOGO\n");
				print_logo(&shape_type);
			}	
			break;

			default:
			{
				pr_info(" Not Defined \n");
			}
			break;
    	}

    }
    return 0;
}

static void parse_cmd(unsigned long args)
{
	int ret = 0;
	ret = copy_from_user(&shape_type, (void __user *)args, sizeof(shape_type_t));
	pr_info("%d Bytes copied \n", ret);

	condition = 1;
    wake_up(&event_queue);
}

/*================================================================
						LOCAL CALLS
=================================================================*/
static loff_t fops_llseek (struct file *pFile, loff_t offset, int whence)
{
	pr_info("in fops_llseek \n");
	return 0;
}

static ssize_t fops_read (struct file *pFile, char __user * buf, size_t count, loff_t *pos)
{
	pr_info("in fops_read \n");
	return 0;
}

static ssize_t fops_write (struct file *pFile, const char __user *buf, size_t count, loff_t *pos)
{
	pr_info("in fops_write \n");
	return 0;
}

static int fops_open(struct inode *pInode, struct file *pFile)
{
	pr_info("in fops_open \n");
	return 0;
}

static int fops_release(struct inode *pInode, struct file *pFile)
{
	pr_info("in fops_release \n");

	return 0;
}

static long fops_unlocked_ioctl(struct file *pFile, unsigned int cmd, unsigned long args)
{
	pr_info("in fops_unlocked_ioctl \n");
	switch(cmd)
	{
		case IOCTL_SET_VALUE:
			pr_info("in IOCTL_SET_VALUE \n");
			parse_cmd(args);
		break;

		case IOCTL_GET_VALUE:
			pr_info("in IOCTL_GET_VALUE \n");
			
		break;

		default:
		{
			pr_info(" Cmds Not defined in Ioctl\n");
			break;
		}
	}

	return 0;
}

static struct file_operations fops = 
{
	.owner 			= THIS_MODULE,
	.open  			= fops_open,
	.write  		= fops_write,
	.read  			= fops_read,
	.llseek 		= fops_llseek,
	.release  		= fops_release,
	.unlocked_ioctl = fops_unlocked_ioctl,
};

static int init_device(struct ssd1306_driver_t *ssd1306_driver)
{
	int ret = 0;
	pr_info("In init_device \n");

	ret = alloc_chrdev_region(&ssd1306_driver->dev_num, 0, 1, SSD1306_NAME);
    if (ret)
    {
    	pr_err("Alloc Chr Dev Region Error [%d]\n", ret);
        return ret;
    }

    ssd1306_driver->class = class_create(THIS_MODULE, SSD1306_CLASS_NAME);
    if(IS_ERR(ssd1306_driver->class))
    {
    	pr_err("ssd1306_class create error \n");
    	ret =  PTR_ERR(ssd1306_driver->class);
    	goto unregister_chr_dev;
    }

    ssd1306_driver->device = device_create(ssd1306_driver->class, NULL, 
    					ssd1306_driver->dev_num, NULL, SSD1306_DEVICE_NAME);

    if(IS_ERR(ssd1306_driver->device))
    {
    	pr_err("ssd1306_device create error \n");
    	ret =  PTR_ERR(ssd1306_driver->device);
    	goto class_destroy;
    }

    cdev_init(&ssd1306_driver->cdev, &fops);
    ret = cdev_add(&ssd1306_driver->cdev, ssd1306_driver->dev_num, 1);
    if (ret)
    {
    	pr_err("Cdev Add Error [%d]\n", ret);
        goto device_destroy;
    }
    ssd1306_driver->cdev.owner = THIS_MODULE;

    pr_info ("init_device OK \n");
	return 0;

device_destroy:
	device_destroy(ssd1306_driver->class, ssd1306_driver->dev_num);

class_destroy:
	class_destroy(ssd1306_driver->class);

unregister_chr_dev:
	unregister_chrdev_region(ssd1306_driver->dev_num, 1);

	return ret;
}

/*================================================================
						STATIC CALLS
=================================================================*/

int ssd_write_cmd(int cmd)
{
	int ret = 0;
	u8 buf[2];
	buf[0] = 0x00;   // command mode
	buf[1] = (u8)cmd;   // display OFF

	pr_info ("ssd_write_cmd [%02x] \n", cmd);
	ret =  i2c_master_send(ssd1306_dev.ssd_client, buf, 2);
	pr_info("after write cmd ret=%d\n", ret);
	return ret;
}

int ssd1306_write_data_multi(char *data, int size)
{
	int ret = 0;
	pr_info ("ssd1306_write_data_multi [%02x] \n", size);
	ret = i2c_master_send(ssd1306_dev.ssd_client,data, size);
	pr_info("after write data ret=%d\n", ret);
	return ret;
}

int ssd1306_write_data(int data)
{
	int ret = 0;
	u8 buf[2];
	buf[0] = 0x40;   // command mode
	buf[1] = (u8)data;   // display OFF

	pr_info ("ssd1306_write_data [%02x] \n", data);
	ret = i2c_master_send(ssd1306_dev.ssd_client, buf, 2);
	pr_info("after write data ret=%d\n", ret);
	return ret;
}

static int initilse_ssd1306(void)
{
	pr_info("In initilse_ssd1306 \n");
	memset(&shape_type, 0x00, sizeof(shape_type_t));

	init_waitqueue_head(&event_queue);

	ssd1306_handle = kthread_create(ssd1306_thread_fn, NULL, "ssd1306_thread");
    if(IS_ERR(ssd1306_handle))
    {
        pr_err("Cann;t Create ssd1306_handle");
        return -1;
    }

    pr_info("Statring Threads\n");
    wake_up_process(ssd1306_handle);
    return 0;
}

static int ssd1306_probe(struct i2c_client *ssd_client, const struct i2c_device_id *ssd_id)
{
	int ret = 0;
	pr_info("In Probe \n");

	ssd1306_dev.ssd_client = ssd_client;
	ret = init_device(&ssd1306_dev);
	if(ret!= 0)
	{
		pr_err("init_device Error\n");
		return ret;
	}

	ret = initilse_ssd1306();
	if(ret!= 0)
	{
		pr_err("initilse_ssd1306 Error\n");
		return ret;
	}
	
	pr_info("ssd1306 Probe Successful \n");
	return 0;
}

static int ssd1306_remove(struct i2c_client *ssd_client)
{
	pr_info("In Remove\n");
	deinit_device(&ssd1306_dev);
	return 0;
}

static int ioctl_cmds(struct i2c_client *client, unsigned int cmd, void *arg)
{
	pr_info("In ioctl_cmds\n");
	return 0;
}

/*================================================================
						INIT CALLS
=================================================================*/
/*--------------------------------------------------------------
	Device Tree Matching ( By .compatible) -> NEW
----------------------------------------------------------------*/
const struct of_device_id match_table_id[] = 
{
	{.name = "ssd1306", .compatible = "raj,ssd1306", .data = (void*)0x0987654321},
	{}/* Null Termination */
};

MODULE_DEVICE_TABLE(of, match_table_id);

/*------------------------------------------------
	Name Matching ( .name) -> LEGACY
---------------------------------------------------*/
const struct i2c_device_id ssd1306_ids[] = 
{
	{.name = "ssd1306", .driver_data = 0x12349876},
	{ }, /* Null Termination */
};

MODULE_DEVICE_TABLE(i2c, ssd1306_ids);

/*------------------------------------------------
			INITILISATON PROBE
---------------------------------------------------*/
static struct i2c_driver ssd1306_i2c_driver = 
{
	.driver = {
		.name	= "ssd1306",
		.of_match_table = match_table_id,
	},
	.probe		= ssd1306_probe,
	.remove		= ssd1306_remove,
	.command 	= ioctl_cmds,
	.id_table	= ssd1306_ids,
};

module_i2c_driver(ssd1306_i2c_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Raj Kumar Mahto");
MODULE_DESCRIPTION("SSD1306 Driver");
MODULE_FIRMWARE("V 1.0");
