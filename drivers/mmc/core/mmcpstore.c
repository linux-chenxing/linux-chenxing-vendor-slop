// SPDX-License-Identifier: GPL-2.0
/*
 * MMC pstore support based on mtdpstore, pstore/blk
 *
 */

#define pr_fmt(fmt) "mmcpstore: " fmt

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/pstore_blk.h>
#include <linux/blkdev.h>
#include <linux/mount.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/file.h>
#include <linux/init_syscalls.h>
#include <linux/mmc/mmc.h>
#include <linux/mmc/host.h>
#include <linux/mmc/card.h>
#include <linux/scatterlist.h>
#include "block.h"
#include "card.h"
#include "core.h"

#define MMC_READ_REQ		0
#define MMC_WRITE_REQ		1
#define MMC_PANIC_WRITE_REQ	2

static struct file *psmmcblk_file;

static struct mmcpstore_context {
	struct pstore_blk_config conf;
	struct pstore_device_info dev;
	struct mmc_card	*card;
	struct mmc_request *mrq;
	sector_t start_sect;
	sector_t size;
	sector_t kmsgsize;
	unsigned long *rmmap;    /* removed bit map */
	unsigned long *usedmap;	 /* used bit map */

} oops_cxt;

static void mmc_wait_for_pstore_req(struct mmc_host *host,
				    struct mmc_request *mrq,
				    int poll)
{
	mrq->use_polling = poll;
	mmc_wait_for_req(host, mrq);
}

static void mmc_prep_req(struct mmc_request *mrq,
		unsigned int sect_offset, unsigned int nsects,
		struct scatterlist *sg, u32 opcode, unsigned int flags)
{
	mrq->cmd->opcode = opcode;
	mrq->cmd->arg = sect_offset;
	mrq->cmd->flags = MMC_RSP_R1 | MMC_CMD_ADTC;

	if (nsects == 1) {
		mrq->stop = NULL;
	} else if (nsects > 1){
		mrq->stop->opcode = MMC_STOP_TRANSMISSION;
		mrq->stop->arg = 0;
		mrq->stop->flags = MMC_RSP_R1B | MMC_CMD_AC;
	}

	mrq->data->blksz = SECTOR_SIZE;
	mrq->data->blocks = nsects;
	mrq->data->flags = flags;
	mrq->data->sg = sg;
	mrq->data->sg_len = 1;
}

static int mmc_send_pstore_req(struct mmc_request *mrq,
		const char *buf, struct mmc_card *card, int write,
		unsigned int sect_offset, unsigned int nsects, u32 opcode)
{
	struct scatterlist sg;
	int ret;

	sg_init_one(&sg, buf, nsects * SECTOR_SIZE);
	mmc_prep_req(mrq, sect_offset, nsects, &sg, opcode,
		write ? MMC_DATA_WRITE : MMC_DATA_READ);
	mmc_set_data_timeout(mrq->data, card);

	mmc_claim_host(card->host);
	mmc_wait_for_pstore_req(card->host, mrq,
				(write == MMC_PANIC_WRITE_REQ)  ? 1 : 0);
	mmc_release_host(card->host);

	ret = mrq->cmd->error ? mrq->cmd->error : mrq->data->error;
	return ret;
}

static int mmcpstore_req(const char *buf,
			 size_t size, sector_t start_sect, loff_t offset, int write)
{
	struct mmcpstore_context *cxt = &oops_cxt;
	struct mmc_card *card = cxt->card;
	struct mmc_request *mrq;
	u32 opcode;
	u32 sect_offset = start_sect + (offset >> SECTOR_SHIFT);
	u32 sect_rem = offset % SECTOR_SIZE;
	u32 nsects  = size >> SECTOR_SHIFT;
	u32 remainder= size % SECTOR_SIZE;
	const char *op_buf = buf;
	const char *tem_buf = NULL;
	int ret;

	if (!size)
		return size;

	dev_dbg(&cxt->card->dev, "start_sect: %lld, offset: %lld, size: %d, write: %d", start_sect, offset, size, write);

	if (sect_rem)
		nsects = nsects +1;

	if (remainder)
		nsects = nsects +1;

	if ((remainder) || (sect_rem))
	{
		tem_buf = kzalloc(nsects * SECTOR_SIZE, GFP_KERNEL);
		if (!tem_buf)
		{
			dev_err(&cxt->card->dev, "kzalloc buffer fail\n");
			goto err;
		}
		op_buf = tem_buf;
	}

	mrq = kzalloc(sizeof(struct mmc_request), GFP_KERNEL);
	if (!mrq)
		goto free_buf;

	mrq->cmd = kzalloc(sizeof(struct mmc_command), GFP_KERNEL);
	if (!mrq->cmd)
		goto free_mrq;

	if (nsects > 1)
	{
		mrq->stop = kzalloc(sizeof(struct mmc_command), GFP_KERNEL);
		if (!mrq->stop)
			goto free_cmd;
	}

	mrq->data = kzalloc(sizeof(struct mmc_data), GFP_KERNEL);
	if (!mrq->data)
		goto free_stop;

	cxt->mrq = mrq;

	if (tem_buf)
	{
		opcode = (nsects > 1) ? MMC_READ_MULTIPLE_BLOCK :
			MMC_READ_SINGLE_BLOCK;

		ret = mmc_send_pstore_req(mrq, op_buf, card, MMC_READ_REQ, sect_offset, nsects, opcode);

        if (ret)
            goto out;

        if (write == MMC_READ_REQ)
        {
            memcpy((void *)buf, (void *)tem_buf + sect_rem, size);
            goto out;
        }
        else
        {
            memcpy((void *)tem_buf + sect_rem, (void *)buf, size);
        }
	}

	if (write == MMC_READ_REQ)
		opcode = (nsects > 1) ? MMC_READ_MULTIPLE_BLOCK :
			MMC_READ_SINGLE_BLOCK;
	else
		opcode = (nsects > 1) ? MMC_WRITE_MULTIPLE_BLOCK :
			MMC_WRITE_BLOCK;

	ret = mmc_send_pstore_req(mrq, op_buf, card, write, sect_offset, nsects, opcode);;

	goto out;

free_stop:
	kfree(mrq->stop);
free_cmd:
	kfree(mrq->cmd);
free_mrq:
	kfree(mrq);
free_buf:
	if (tem_buf)
		kfree(tem_buf);
err:
	return -EINVAL;

out:
	kfree(mrq->data);
	kfree(mrq->stop);
	kfree(mrq->cmd);
	kfree(mrq);
	if (tem_buf)
		kfree(tem_buf);

	return ret;
}

static inline void mmcpstore_mark_used(struct mmcpstore_context *cxt,
		loff_t off)
{
	u64 zonenum = div_u64(off, cxt->conf.kmsg_size);

	dev_dbg(&cxt->card->dev, "mark zone %llu used\n", zonenum);
	set_bit(zonenum, cxt->usedmap);
}

static inline void mmcpstore_mark_unused(struct mmcpstore_context *cxt,
		loff_t off)
{
	u64 zonenum = div_u64(off, cxt->conf.kmsg_size);

	dev_dbg(&cxt->card->dev, "mark zone %llu unused\n", zonenum);
	clear_bit(zonenum, cxt->usedmap);
}

static inline void mmcpstore_block_mark_unused(struct mmcpstore_context *cxt,
		loff_t off)
{
	u32 zonecnt = (cxt->card->erase_size << 9) / cxt->conf.kmsg_size;
	u64 zonenum;

	off = ALIGN_DOWN(off, (cxt->card->erase_size << 9));
	zonenum = div_u64(off, cxt->conf.kmsg_size);
	while (zonecnt > 0) {
		dev_dbg(&cxt->card->dev, "mark zone %llu unused\n", zonenum);
		clear_bit(zonenum, cxt->usedmap);
		zonenum++;
		zonecnt--;
	}
}

static inline int mmcpstore_is_used(struct mmcpstore_context *cxt, loff_t off)
{
	u64 zonenum = div_u64(off, cxt->conf.kmsg_size);

	return test_bit(zonenum, cxt->usedmap);
}

static int mmcpstore_block_is_used(struct mmcpstore_context *cxt,
		loff_t off)
{
	u32 zonecnt = (cxt->card->erase_size << 9) / cxt->conf.kmsg_size;
	u64 zonenum;

	off = ALIGN_DOWN(off, (cxt->card->erase_size << 9));
	zonenum = div_u64(off, cxt->conf.kmsg_size);
	while (zonecnt > 0) {
		if (test_bit(zonenum, cxt->usedmap))
			return true;
		zonenum++;
		zonecnt--;
	}
	return false;
}

static int mmcpstore_is_empty(struct mmcpstore_context *cxt, char *buf,
		size_t size)
{
	size_t sz;
	int i;

	sz = min_t(uint32_t, size, SECTOR_SIZE / 4);
	for (i = 0; i < sz; i++) {
		if (buf[i] != (char)0x00)
			return false;
	}

	return true;
}

static void mmcpstore_mark_removed(struct mmcpstore_context *cxt, loff_t off)
{
	u64 zonenum = div_u64(off, cxt->conf.kmsg_size);

	dev_dbg(&cxt->card->dev, "mark zone %llu removed\n", zonenum);
	set_bit(zonenum, cxt->rmmap);
}

static void mmcpstore_block_clear_removed(struct mmcpstore_context *cxt,
		loff_t off)
{
	u32 zonecnt = (cxt->card->erase_size << 9) / cxt->conf.kmsg_size;
	u64 zonenum;

	off = ALIGN_DOWN(off, (cxt->card->erase_size << 9));
	zonenum = div_u64(off, cxt->conf.kmsg_size);
	while (zonecnt > 0) {
		clear_bit(zonenum, cxt->rmmap);
		zonenum++;
		zonecnt--;
	}
}

static int mmcpstore_block_is_removed(struct mmcpstore_context *cxt,
		loff_t off)
{
	u32 zonecnt = (cxt->card->erase_size << 9) / cxt->conf.kmsg_size;
	u64 zonenum;

	off = ALIGN_DOWN(off, (cxt->card->erase_size << 9));
	zonenum = div_u64(off, cxt->conf.kmsg_size);
	while (zonecnt > 0) {
		if (test_bit(zonenum, cxt->rmmap))
			return true;
		zonenum++;
		zonecnt--;
	}
	return false;
}

static int mmcpstore_erase_do(struct mmcpstore_context *cxt, loff_t off)
{
	int ret;

	off = ALIGN_DOWN(off, (cxt->card->erase_size << 9));
	dev_dbg(&cxt->card->dev, "try to erase off 0x%llx\n", off);

	mmc_claim_host(cxt->card->host);
	ret = mmc_erase(cxt->card, (cxt->start_sect + (off >> 9)), cxt->card->erase_size,
			MMC_ERASE_ARG);
	mmc_release_host(cxt->card->host);
	if (!ret)
		mmcpstore_block_clear_removed(cxt, off);
	else
		dev_err(&cxt->card->dev,
			"erase of region [0x%llx, 0x%llx] on \"%s\" failed\n",
			off, (unsigned long long) (cxt->card->erase_size << 9),
			cxt->conf.device);

	return ret;
}

/*
 * called while removing file
 *
 * Avoiding over erasing, do erase block only when the whole block is unused.
 * If the block contains valid log, do erase lazily on flush_removed() when
 * unregister.
 */
static ssize_t mmcpstore_erase(size_t size, loff_t off)
{
	struct mmcpstore_context *cxt = &oops_cxt;

	mmcpstore_mark_unused(cxt, off);

	/* If the block still has valid data, mmcpstore do erase lazily */
	if (likely(mmcpstore_block_is_used(cxt, off))) {
		mmcpstore_mark_removed(cxt, off);
		return 0;
	}

	/* all zones are unused, erase it */
	return mmcpstore_erase_do(cxt, off);
}

/*
 * What is security for mmcpstore?
 * As there is no erase for panic case, we should ensure at least one zone
 * is writable. Otherwise, panic write will fail.
 * If zone is used, write operation will return -ENOMSG, which means that
 * pstore/blk will try one by one until gets an empty zone. So, it is not
 * needed to ensure the next zone is empty, but at least one.
 */
static int mmcpstore_security(struct mmcpstore_context *cxt, loff_t off)
{
	int ret = 0, i;
	u32 zonenum = (u32)div_u64(off, cxt->conf.kmsg_size);
	u32 zonecnt = (u32)div_u64(cxt->size, cxt->conf.kmsg_size);
	u32 blkcnt = (u32)div_u64(cxt->size, (cxt->card->erase_size << 9));
	u32 erasesize = cxt->card->erase_size << 9;

	for (i = 0; i < zonecnt; i++) {
		u32 num = (zonenum + i) % zonecnt;

		/* found empty zone */
		if (!test_bit(num, cxt->usedmap))
			return 0;
	}

	/* If there is no any empty zone, we have no way but to do erase */
	while (blkcnt--) {
		div64_u64_rem(off + erasesize, cxt->size, (u64 *)&off);

		ret = mmcpstore_erase_do(cxt, off);
		if (!ret) {
			mmcpstore_block_mark_unused(cxt, off);
			break;
		}
	}

	if (ret)
		dev_err(&cxt->card->dev, "all blocks bad!\n");

	dev_dbg(&cxt->card->dev, "end security\n");

	return ret;
}

static ssize_t mmcpstore_panic_write(const char *buf, size_t size, loff_t off)
{
	struct mmcpstore_context *cxt = &oops_cxt;
	int ret;

	/* zone is used, please try next one */
	if (mmcpstore_is_used(cxt, off))
		return -ENOMSG;
	if (!size)
		return size;

	ret = mmcpstore_req(buf, size, cxt->start_sect, off,
			    MMC_PANIC_WRITE_REQ);
	if (ret)
	{
		dev_err(&cxt->card->dev, "panic write failure at %lld (%zu written), err %d\n",
				off, size, ret);
		return 0;
	}

	mmcpstore_mark_used(cxt, off);
	dev_dbg(&cxt->card->dev, "mmcpstore panic write %zu\n", size);

	return size;
}

static ssize_t mmcpstore_write(const char *buf, size_t size, loff_t off)
{
	/* Console/Ftrace backend may handle buffer until flush dirty zones */
	if (in_interrupt() || irqs_disabled())
		return -EBUSY;

	return kernel_write(psmmcblk_file, (void *)buf, size, &off);
}

static ssize_t mmcpstore_read(char *buf, size_t size, loff_t off)
{
	struct mmcpstore_context *cxt = &oops_cxt;
	ssize_t rcnt;

	rcnt = kernel_read(psmmcblk_file, (void *)buf, size, &off);
	if (rcnt != size) {
		dev_err(&cxt->card->dev, "read failure at %lld (%zu written), rcnt %zu\n",
				off, size, rcnt);
		return (int)rcnt < 0 ? (int)rcnt : -EIO;
	}

	if (mmcpstore_is_empty(cxt, buf, size))
		mmcpstore_mark_unused(cxt, off);
	else
		mmcpstore_mark_used(cxt, off);

    if (cxt->conf.pmsg_size)
    {
        if (div_u64(off, cxt->conf.pmsg_size) == 0)
            mmcpstore_mark_unused(cxt, off);

        if ((cxt->conf.console_size) && (div_u64(off, cxt->conf.pmsg_size) == 1))
            mmcpstore_mark_unused(cxt, off);
    }
    else if ((cxt->conf.console_size) && (div_u64(off, cxt->conf.console_size) == 0))
		mmcpstore_mark_unused(cxt, off);

	mmcpstore_security(cxt, off);

	return size;
}

static const char devname[] = "/dev/pstore-blk";
static int mmcpstore_get_blkfile(const char *initial_devname)
{

	/*
	 * During early boot the real root file system hasn't been
	 * mounted yet, and no device nodes are present yet. Use the
	 * same scheme to find the device that we use for mounting
	 * the root file system.
	 */
	int ret = -ENODEV;
	struct inode *inode;
	dev_t dev = name_to_dev_t(initial_devname);

	if (!dev) {
		pr_err("failed to resolve '%s'!\n", initial_devname);
		return ret;
	}

	init_unlink(devname);
	init_mknod(devname, S_IFBLK | 0600, new_encode_dev(dev));

	psmmcblk_file = filp_open(devname, O_RDWR | O_DSYNC | O_NOATIME | O_EXCL, 0);
	if (IS_ERR(psmmcblk_file)) {
		ret = PTR_ERR(psmmcblk_file);
		pr_err("failed to open '%s': %d!\n", devname, ret);
		goto err;
	}

	inode = file_inode(psmmcblk_file);
	if (!S_ISBLK(inode->i_mode)) {
		pr_err("'%s' is not block device!\n", devname);
		goto err_fput;
	}

	inode = I_BDEV(psmmcblk_file->f_mapping->host)->bd_inode;

	return 0;

err_fput:
	fput(psmmcblk_file);
err:
	psmmcblk_file = NULL;

	return ret;
}

static struct block_device *mmcpstore_open_backend(const char *device)
{
	struct block_device *bdev;
	dev_t devt;

	bdev = blkdev_get_by_path(device, FMODE_READ, NULL);

	if (IS_ERR(bdev)) {
		devt = name_to_dev_t(device);

		if (devt == 0)
			return ERR_PTR(-ENODEV);

		bdev = blkdev_get_by_dev(devt, FMODE_READ, NULL);
		if (IS_ERR(bdev))
			return bdev;
	}

	return bdev;
}

static void mmcpstore_close_backend(struct block_device *bdev)
{
	if (!bdev)
		return;
	blkdev_put(bdev, FMODE_READ);
}

static inline sector_t mmcpstore_get_partition_start(struct block_device *bdev)
{
	return bdev->bd_start_sect;
}

static inline sector_t mmcpstore_get_partition_size(struct block_device *bdev)
{
	return bdev->bd_nr_sectors;
}

void mmcpstore_register(struct mmc_card *card, const char *disk_name)
{
	struct mmcpstore_context *cxt = &oops_cxt;
	struct pstore_blk_config *conf = &cxt->conf;
	struct block_device *bdev;
	int ret;
	unsigned long longcnt;

	ret = pstore_blk_get_config(conf);
	if (!conf->device[0]) {
		pr_debug("psblk backend is empty\n");
		return;
	}

	bdev =  mmcpstore_open_backend(conf->device);
	if (IS_ERR(bdev)) {
		pr_err("%s failed to open with %ld\n",
		conf->device, PTR_ERR(bdev));
		return;
	}

#if 0
	if (strcmp(bdev->bd_part->info->volname, "pstore"))
	{
		dev_err(&card->dev, "found matching mmc device %s failed, now is %s \n", pstore, bdev->bd_part->info->volname);
		return;
	}
#endif

	cxt->start_sect = mmcpstore_get_partition_start(bdev);
	cxt->size = mmcpstore_get_partition_size(bdev) * SECTOR_SIZE;
	cxt->kmsgsize = cxt->size - conf->pmsg_size - conf->console_size;
	cxt->card = card;

	mmcpstore_close_backend(bdev);

	ret = mmcpstore_get_blkfile(conf->device);
	if (ret) {
		pr_err("%s registering with psblk failed (%d)\n",
		       conf->device, ret);
		goto out;
	}

	if (cxt->kmsgsize < conf->kmsg_size * 2) {
		dev_err(&card->dev, "pstore partition %s not big enough( %lld < %ld)\n",
			disk_name, cxt->size, (conf->kmsg_size * 2 + conf->pmsg_size + conf->console_size));
		return;
	}

#if 0
	if (cxt->size < (cxt->card->erase_size << 9) * 2) {
		dev_err(&card->dev, "pstore partition %s not big enough( %lld < %d)\n",
			disk_name, cxt->size, (cxt->card->erase_size << 9));
		return;
	}
#endif

	if (unlikely(conf->kmsg_size % SECTOR_SIZE)) {
		dev_err(&cxt->card->dev,
			"record size %lu KB must align to %d Bytes\n",
			conf->kmsg_size / 1024,
			SECTOR_SIZE);
		goto out;
	}

	longcnt = BITS_TO_LONGS(div_u64(cxt->size, conf->kmsg_size));
	cxt->rmmap = kcalloc(longcnt, sizeof(long), GFP_KERNEL);
	if (!cxt->rmmap)
		goto out;

	cxt->usedmap = kcalloc(longcnt, sizeof(long), GFP_KERNEL);
	if (!cxt->usedmap) {
		kfree(cxt->rmmap);
		goto out;
	}

	cxt->dev.flags = PSTORE_FLAGS_DMESG | PSTORE_FLAGS_CONSOLE |
			 PSTORE_FLAGS_PMSG;
	cxt->dev.zone.read = mmcpstore_read;
	cxt->dev.zone.write = mmcpstore_write;
	cxt->dev.zone.erase = mmcpstore_erase;
	cxt->dev.zone.panic_write = mmcpstore_panic_write;
	cxt->dev.zone.total_size = cxt->size;

	ret = register_pstore_device(&cxt->dev);
	if (ret) {
		pr_err("%s registering with psblk failed (%d)\n",
		       conf->device, ret);
		goto out;
	}

	pr_info("%s start sector %lld size %lld(byte) registered as psblk backend\n",
		conf->device, cxt->start_sect, cxt->size);
	pr_info("%s erase_size %d sector size %d console size %lu pmesg size %lu kmesg size %lu\n", conf->device,
		(cxt->card->erase_size << 9), SECTOR_SIZE, conf->console_size, conf->pmsg_size, conf->kmsg_size);

	return;

out:
	pr_info("%s register pstoreblk backend device failed\n", conf->device);
}

static int mmcpstore_flush_removed_do(struct mmcpstore_context *cxt,
				      loff_t off, size_t size)
{
	u_char *buf;
	int ret;

	buf = kmalloc((cxt->card->erase_size << 9), GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	/* 1st. read to cache */
	ret = mmcpstore_read(buf, (cxt->card->erase_size << 9), off);
	if (ret < 0)
		goto free;

	/* 2nd. erase block */
	ret = mmcpstore_erase_do(cxt, off);
	if (ret)
		goto free;

	/* 3rd. write back */
	while (size) {
		unsigned int zonesize = cxt->conf.kmsg_size;

		/* there is valid data on block, write back */
		if (mmcpstore_is_used(cxt, off)) {
			ret = mmcpstore_req(buf, zonesize, cxt->start_sect, off,
					    MMC_WRITE_REQ);

			if (ret)
				dev_err(&cxt->card->dev,
					"write failure at %lld (%u bytes), err %d\n",
					off, zonesize, ret);
		}

		off += zonesize;
		size -= min_t(unsigned int, zonesize, size);
	}

free:
	kfree(buf);
	return ret;
}


/*
 * What does mmcpstore_flush_removed() do?
 * When user remove any log file on pstore filesystem, mmcpstore should do
 * something to ensure log file removed. If the whole block is no longer used,
 * it's nice to erase the block. However if the block still contains valid log,
 * what mmcpstore can do is to erase and write the valid log back.
 */
static int mmcpstore_flush_removed(struct mmcpstore_context *cxt)
{
	int ret;
	loff_t off;
	u32 blkcnt = (u32)div_u64(cxt->size, (cxt->card->erase_size << 9));

	for (off = 0; blkcnt > 0; blkcnt--, off += (cxt->card->erase_size << 9)) {

		ret = mmcpstore_block_is_removed(cxt, off);
		if (!ret)
			continue;

		ret = mmcpstore_flush_removed_do(cxt, off, (cxt->card->erase_size << 9));
		if (ret)
			return ret;
	}
	return 0;
}

void unregister_mmcpstore(void)
{
	struct mmcpstore_context *cxt = &oops_cxt;

	mmcpstore_flush_removed(cxt);
	unregister_pstore_device(&cxt->dev);
	kfree(cxt->usedmap);
	kfree(cxt->rmmap);
	cxt->card = NULL;
	if (psmmcblk_file) {
		fput(psmmcblk_file);
		psmmcblk_file = NULL;
	}
}

