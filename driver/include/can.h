#ifndef __CAN_H__
#define __CAN_H__

#include "cmn.h"
/* #include "axera_type.h" */

#ifndef true
#define true    1
#endif

#ifndef false
#define false   0
#endif

#ifndef ssize_t
typedef long	ssize_t;
#endif

#ifndef bool
typedef uint8_t	bool;
#endif

struct dm_can_device {
	unsigned long base;
	uint32_t clock_hz;
};

enum can_mode {
	E_CAN_MODE_CAN = 0U,
	E_CAN_MODE_CANFD,
	E_CAN_MODE_MAX,
};

enum can_frame_type {
	E_CAN_FRAME_TYPE_DATA = 0U,	/* data frame */
	E_CAN_FRAME_TYPE_REMOTE,	/* remote frame */
	E_CAN_FRAME_TYPE_MAX,
};

enum can_frame_format {
	E_CAN_FRAME_FORMAT_STANDARD = 0U,	/* standard frame */
	E_CAN_FRAME_FORMAT_EXTEND,			/* extend frame */
	E_CAN_FRAME_FORMAT_MAX,
};

enum can_frame_length {
	E_CAN_FRAME_LENGTH_0 = 0,
	E_CAN_FRAME_LENGTH_1,
	E_CAN_FRAME_LENGTH_2,
	E_CAN_FRAME_LENGTH_3,
	E_CAN_FRAME_LENGTH_4,
	E_CAN_FRAME_LENGTH_5,
	E_CAN_FRAME_LENGTH_6,
	E_CAN_FRAME_LENGTH_7,
	E_CAN_FRAME_LENGTH_8,
	E_CAN_FRAME_LENGTH_12,
	E_CAN_FRAME_LENGTH_16,
	E_CAN_FRAME_LENGTH_20,
	E_CAN_FRAME_LENGTH_24,
	E_CAN_FRAME_LENGTH_32,
	E_CAN_FRAME_LENGTH_48,
	E_CAN_FRAME_LENGTH_64,
	E_CAN_FRAME_LENGTH_MAX,
};

enum can_filter_format {
	E_CAN_FT_FORMAT_ONE = 0U,
	E_CAN_FT_FORMAT_TWO,
	E_CAN_FT_FORMAT_RANGE,
	E_CAN_FT_FORMAT_MAX,
};

struct can_filter_table {
	enum can_frame_type type;
	enum can_filter_format format;
	uint32_t id0;
	uint32_t id1;
};

struct can_rate_info {
	uint32_t bit_rate;	/* can bit rate in bps, for classical CAN or FD nominal bit rate */
	uint32_t bit_ratefd;/* CANFD data bit rate */
};

struct can_filter_info {
	uint32_t filter_standard_num;
	struct can_filter_table *filter_st;
	uint32_t filter_extended_num;
	struct can_filter_table *filter_ex;
};

struct can_frame_info {
	enum can_mode mode;
	enum can_frame_type type;
	enum can_frame_format format;
	uint32_t id;
	enum can_frame_length len;
	uint8_t *buf;
};

#ifndef PRODUCT_SBL_DL
typedef void (*can_rx_isr_cb_type)(struct dm_can_device *plat, void *data);
#endif
/**
 * struct struct dm_can_ops - Driver model operations
 *
 * The uclass interface is implemented by all can devices which use
 * driver model.
 */
struct dm_can_ops {
	#ifndef PRODUCT_SBL_DL
	/**
	 * can_recv_isr_cb() - Recv a CAN or CANFD frame used enhance fifo intterupt mode
	 *
	 * @plat: Device info
	 * @buf: The data recv
	 * @len: length of need
	 * @return The number of recv, or -ve on error
	 */
	void (*can_recv_isr_cb)(struct dm_can_device *plat,void *data);
	#endif
	/**
	 * can_recv() - Recv a CAN or CANFD frame
	 *
	 * @plat: Device info
	 * @buf: The data recv
	 * @len: length of need
	 * @return The number of recv, or -ve on error
	 */
	ssize_t (*can_recv)(struct dm_can_device *plat, struct can_frame_info *buf, uint32_t len);
	/**
	 * can_xfer() - Send a CAN or CANFD frame
	 *
	 * @plat: Device info
	 * @frame: The data to send
	 * @return 0 if OK, -ve on error
	 */
	int (*can_xfer)(struct dm_can_device *plat, const struct can_frame_info *frame);
	/**
	 * can_setrate() - Set up the can bitrate
	 *
	 * Set up a new config for this device.
	 *
	 * @plat: Device info
	 * @configs: config info
	 * @return 0 if OK, -ve on error
	 */
	int (*can_setrate)(struct dm_can_device *plat, struct can_rate_info configs);
	/**
	 * can_setfilter() - Set up the can filter table
	 *
	 * Set up a new config for this device.
	 *
	 * @plat: Device info
	 * @configs: config info
	 * @return 0 if OK, -ve on error
	 */
	int (*can_setfilter)(struct dm_can_device *plat, struct can_filter_info configs);
	/**
	 * can_init() - init can controller
	 *
	 * @plat: Device info
	 * @return 0 if OK, -ve on error
	 */
	int (*can_init)(struct dm_can_device *plat);
};

struct udevice {
	struct dm_can_ops *ops;
	struct dm_can_device *plat;
};

/* Access the serial operations for a device */
#define can_get_ops(dev)	((struct dm_can_ops *)(dev)->ops)

int dm_can_setrate(struct udevice *dev, struct can_rate_info configs);
int dm_can_setfilter(struct udevice *dev, struct can_filter_info configs);
#ifndef PRODUCT_SBL_DL
void dm_can_recv_isr_cb_register(struct udevice *dev,can_rx_isr_cb_type pfucn);
#endif
ssize_t dm_can_recv(struct udevice *dev, struct can_frame_info *buf, uint32_t len);
int dm_can_xfer(struct udevice *dev, const struct can_frame_info *frame);
int dm_can_init(struct udevice *dev);

#ifndef PRODUCT_SBL_DL
void dm_can_uclassregister(struct udevice *udev,unsigned long Can_Base);
#else
void dm_can_uclassregister(struct udevice *udev);
#endif

#ifndef PRODUCT_SBL_DL
void dm_can_deviceregister_canbase(struct udevice *udev,unsigned long Can_Base);
#else
void dm_can_deviceregister(struct udevice *udev);
#endif

#endif
