/*
 * Anyka AK3918AV130 Ethernet HAL.
 *
 * Reconstructed from the stock ak_gmac.o dump and the SDK ak_gmac_if.h.
 * The archive is a renamed Synopsys synopGMAC HAL: the gmacdev argument is
 * gone, and register access goes through the global ak_gmac_if table.
 */
#include <linux/kernel.h>
#include <linux/types.h>

#include "ak_gmac_if.h"

static ak_gmac_if_t *ak_gmac_if;

#define PHY_BUSY_DELAY_US	1000
#define PHY_BUSY_RETRIES	0x270f
#define RESET_DELAY_US		0x2710
#define RESET_POLL_RETRIES	0xfffe
#define WAKEUP_WRITE_DELAY_US	10

/* Enhanced descriptor length-word bits used by the stock object. */
#define AK_DESC_CHAIN		0x01000000
#define AK_DESC_END_OF_RING	0x02000000
#define AK_DESC_CIC_MASK	0x18000000
#define AK_DESC_CIC_IPV4HDR	0x08000000
#define AK_DESC_CIC_TCPONLY	0x10000000
#define AK_DESC_LEN_MASK	0x003fffff

static volatile uint32_t *mac_reg(uint32_t offset)
{
	return (volatile uint32_t *)(ak_gmac_if->MacBase + offset);
}

static volatile uint32_t *dma_reg(uint32_t offset)
{
	return (volatile uint32_t *)(ak_gmac_if->DmaBase + offset);
}

static uint32_t mac_read(uint32_t offset)
{
	return *mac_reg(offset);
}

static void mac_write(uint32_t offset, uint32_t value)
{
	*mac_reg(offset) = value;
}

static void mac_set(uint32_t offset, uint32_t bits)
{
	mac_write(offset, mac_read(offset) | bits);
}

static void mac_clear(uint32_t offset, uint32_t bits)
{
	mac_write(offset, mac_read(offset) & ~bits);
}

static uint32_t dma_read(uint32_t offset)
{
	return *dma_reg(offset);
}

static void dma_write(uint32_t offset, uint32_t value)
{
	*dma_reg(offset) = value;
}

static void dma_set(uint32_t offset, uint32_t bits)
{
	dma_write(offset, dma_read(offset) | bits);
}

static void dma_clear(uint32_t offset, uint32_t bits)
{
	dma_write(offset, dma_read(offset) & ~bits);
}

void ak_gmac_if_init(ak_gmac_if_t *gmac_if)
{
	if (gmac_if)
		ak_gmac_if = gmac_if;
}

uint32_t ak_gmac_if_version(void)
{
	return AK_GMAC_IF_VERSION(1, 0, 0);
}

uint32_t ak_gmac_read_reg(uintptr_t regbase, uint32_t regoffset)
{
	return *(volatile uint32_t *)(regbase + regoffset);
}

void ak_gmac_write_reg(uintptr_t regbase, uint32_t regoffset, uint32_t regdata)
{
	*(volatile uint32_t *)(regbase + regoffset) = regdata;
}

int ak_gmac_read_phy_reg(uint32_t RegOffset, uint16_t *data)
{
	uint32_t addr;
	int retries;

	addr = ((ak_gmac_if->PhyBase & 0x1f) << GmiiDevShift) |
	       ((RegOffset & 0x1f) << GmiiRegShift) |
	       GmiiBusy | ak_gmac_if->get_mdio_clk();
	mac_write(GmacGmiiAddr, addr);
	if (mac_read(GmacGmiiAddr) & GmiiBusy) {
		ak_gmac_if->sys_udelay(PHY_BUSY_DELAY_US);
		for (retries = PHY_BUSY_RETRIES; retries; retries--) {
			if (!(mac_read(GmacGmiiAddr) & GmiiBusy))
				break;
			ak_gmac_if->sys_udelay(PHY_BUSY_DELAY_US);
		}
		if (!retries)
			return -ESYNOPGMACPHYERR;
	}
	*data = (uint16_t)mac_read(GmacGmiiData);
	return ESYNOPGMACNOERR;
}

int ak_gmac_write_phy_reg(uint32_t RegOffset, uint16_t data)
{
	uint32_t addr;
	int retries;

	mac_write(GmacGmiiData, data);
	addr = ((ak_gmac_if->PhyBase & 0x1f) << GmiiDevShift) |
	       ((RegOffset & 0x1f) << GmiiRegShift) |
	       GmiiWrite | GmiiBusy | ak_gmac_if->get_mdio_clk();
	mac_write(GmacGmiiAddr, addr);
	if (mac_read(GmacGmiiAddr) & GmiiBusy) {
		ak_gmac_if->sys_udelay(PHY_BUSY_DELAY_US);
		for (retries = PHY_BUSY_RETRIES; retries; retries--) {
			if (!(mac_read(GmacGmiiAddr) & GmiiBusy))
				break;
			ak_gmac_if->sys_udelay(PHY_BUSY_DELAY_US);
		}
		if (!retries) {
			ak_gmac_if->sys_pr_err("read phy time out err!\n");
			return -ESYNOPGMACPHYERR;
		}
	}
	return ESYNOPGMACNOERR;
}

void ak_gmac_mmc_counters_reset(void)
{
	/* Stock clears the reset bit rather than setting it. */
	mac_clear(GmacMmcCntrl, GmacMmcCounterReset);
}

void ak_gmac_mmc_counters_disable_rollover(void)
{
	mac_set(GmacMmcCntrl, GmacMmcCounterStopRollover);
}

uint32_t ak_gmac_read_mmc_rx_int_status(void)
{
	return mac_read(GmacMmcIntrRx);
}

uint32_t ak_gmac_read_mmc_tx_int_status(void)
{
	return mac_read(GmacMmcIntrTx);
}

int ak_gmac_reset(void)
{
	int retries;

	dma_write(DmaBusMode, 1);
	ak_gmac_if->sys_udelay(RESET_DELAY_US);
	if (!(dma_read(DmaBusMode) & 1))
		return 0;
	for (retries = RESET_POLL_RETRIES; retries; retries--) {
		if (!(dma_read(DmaBusMode) & 1))
			return 0;
	}
	ak_gmac_if->sys_pr_err("No find phy small board!\n");
	return -1;
}

int ak_gmac_set_mac_addr(uint32_t MacHigh, uint32_t MacLow, uint8_t *MacAddr)
{
	mac_write(MacHigh, MacAddr[4] | (MacAddr[5] << 8));
	mac_write(MacLow, MacAddr[0] | (MacAddr[1] << 8) |
			  (MacAddr[2] << 16) | (MacAddr[3] << 24));
	return 0;
}

int ak_gmac_get_mac_addr(uint32_t MacHigh, uint32_t MacLow, uint8_t *MacAddr)
{
	uint32_t high = mac_read(MacHigh);
	uint32_t low = mac_read(MacLow);

	MacAddr[5] = high >> 8;
	MacAddr[4] = high;
	MacAddr[3] = low >> 24;
	MacAddr[2] = low >> 16;
	MacAddr[1] = low >> 8;
	MacAddr[0] = low;
	return 0;
}

uint32_t ak_gmac_get_version(void)
{
	return mac_read(GmacVersion);
}

void ak_gmac_enable_interrupt(uint32_t interrupts)
{
	dma_write(DmaInterrupt, interrupts);
}

void ak_gmac_disable_interrupt_all(void)
{
	dma_write(DmaInterrupt, 0);
}

bool ak_gmac_is_magic_packet_received(void)
{
	return (mac_read(GmacPmtCtrlStatus) >> 5) & 1;
}

bool ak_gmac_is_wakeup_frame_received(void)
{
	return (mac_read(GmacPmtCtrlStatus) >> 6) & 1;
}

void ak_gmac_pmt_int_enable(void)
{
	mac_clear(GmacInterruptMask, GmacPmtIntMask);
}

void ak_gmac_pmt_int_disable(void)
{
	mac_set(GmacInterruptMask, GmacPmtIntMask);
}

void ak_gmac_rx_enable(void)
{
	mac_set(GmacConfig, GmacRxEnable);
}

void ak_gmac_rx_disable(void)
{
	mac_clear(GmacConfig, GmacRx);
}

void ak_gmac_enable_dma_rx(void)
{
	dma_set(DmaControl, DmaRxStart);
}

void ak_gmac_enable_dma_tx(void)
{
	dma_set(DmaControl, DmaTxStart);
}

void ak_gmac_tx_enable(void)
{
	mac_set(GmacConfig, GmacTxEnable);
}

void ak_gmac_tx_disable(void)
{
	mac_clear(GmacConfig, GmacTx);
}

uint32_t ak_gmac_get_interrupt_type(void)
{
	uint32_t status = dma_read(DmaStatus);
	uint32_t type = 0;

	dma_write(DmaStatus, status);
	if (status & DmaIntBusError)
		type = synopGMACDmaError;
	if (status & DmaIntRxCompleted)
		type |= synopGMACDmaRxNormal;
	if (status & DmaIntRxNoBuffer)
		type |= synopGMACDmaRxAbnormal;
	if (status & DmaIntRxStopped)
		type |= synopGMACDmaRxStopped;
	if (status & DmaIntTxCompleted)
		type |= synopGMACDmaTxNormal;
	if (status & DmaIntTxUnderflow)
		type |= synopGMACDmaTxAbnormal;
	if (status & DmaIntTxStopped)
		type |= synopGMACDmaTxStopped;
	return type;
}

void ak_gmac_enable_rx_chksum_offload(void)
{
	mac_set(GmacConfig, GmacRxIpcOffload);
}

void ak_gmac_rx_tcpip_chksum_drop_enable(void)
{
	dma_clear(DmaControl, DmaDisableDropTcpCs);
}

bool ak_gmac_is_tx_ipv4header_checksum_error(uint32_t status)
{
	return (status >> 16) & 1;
}

bool ak_gmac_is_tx_payload_checksum_error(uint32_t status)
{
	return (status >> 12) & 1;
}

uint32_t ak_gmac_is_rx_checksum_error(uint32_t status)
{
	status &= DescRxChkBit0 | DescRxChkBit5 | DescRxChkBit7;
	if (status == 0)
		return RxLenLT600;
	if (status == DescRxChkBit0)
		return RxIpHdrPayLoadChkBypass;
	if (status == (DescRxChkBit7 | DescRxChkBit0))
		return RxChkBypass;
	if (status == DescRxChkBit5)
		return RxNoChkError;
	if (status == (DescRxChkBit5 | DescRxChkBit0))
		return RxPayLoadChkError;
	if (status == (DescRxChkBit7 | DescRxChkBit5))
		return RxIpHdrChkError;
	if (status == (DescRxChkBit7 | DescRxChkBit5 | DescRxChkBit0))
		return RxIpHdrPayLoadChkError;
	return RxIpHdrPayLoadRes;
}

void ak_gmac_disable_dma_tx(void)
{
	dma_clear(DmaControl, DmaTxStart);
}

void ak_gmac_disable_dma_rx(void)
{
	dma_clear(DmaControl, DmaRxStart);
}

bool ak_gmac_is_rx_desc_chained(DmaDesc *desc)
{
	return (desc->length >> 24) & 1;
}

bool ak_gmac_is_tx_desc_chained(DmaDesc *desc)
{
	return (desc->length >> 24) & 1;
}

void ak_gmac_take_desc_ownership(DmaDesc *desc)
{
	if (desc)
		desc->status &= ~DescOwnByDma;
}

void ak_gmac_rx_desc_init_ring(DmaDesc *desc, bool last_ring_desc)
{
	desc->status = 0;
	desc->length = last_ring_desc ? AK_DESC_END_OF_RING : 0;
	desc->buffer1 = 0;
	desc->buffer2 = 0;
	desc->data1 = 0;
	desc->data2 = 0;
}

void ak_gmac_tx_desc_init_ring(DmaDesc *desc, bool last_ring_desc)
{
	desc->status = 0;
	desc->length = last_ring_desc ? AK_DESC_END_OF_RING : 0;
	desc->buffer1 = 0;
	desc->buffer2 = 0;
	desc->data1 = 0;
	desc->data2 = 0;
}

int ak_gmac_set_dma_bus_mode(uint32_t init_value)
{
	dma_write(DmaBusMode, init_value);
	return 0;
}

int ak_gmac_set_dma_control(uint32_t init_value)
{
	dma_write(DmaControl, init_value);
	return 0;
}

void ak_gmac_set_rx_desc_base(uint32_t rx_base_addr)
{
	dma_write(DmaRxBaseAddr, rx_base_addr);
}

void ak_gmac_set_tx_desc_base(uint32_t tx_base_addr)
{
	dma_write(DmaTxBaseAddr, tx_base_addr);
}

void ak_gmac_wd_enable(void)
{
	mac_clear(GmacConfig, GmacWatchdog);
}

void ak_gmac_jab_enable(void)
{
	/* Stock sets the jabber-disable bit. */
	mac_set(GmacConfig, GmacJabber);
}

void ak_gmac_frame_burst_enable(void)
{
	mac_set(GmacConfig, GmacFrameBurstEnable);
}

void ak_gmac_jumbo_frame_disable(void)
{
	mac_clear(GmacConfig, GmacJumboFrame);
}

void ak_gmac_rx_own_enable(void)
{
	mac_clear(GmacConfig, GmacRxOwn);
}

void ak_gmac_loopback_off(void)
{
	mac_clear(GmacConfig, GmacLoopback);
}

void ak_gmac_set_full_duplex(void)
{
	mac_set(GmacConfig, GmacFullDuplex);
}

void ak_gmac_set_half_duplex(void)
{
	mac_clear(GmacConfig, GmacDuplex);
}

void ak_gmac_retry_enable(void)
{
	mac_clear(GmacConfig, GmacRetry);
}

void ak_gmac_pad_crc_strip_disable(void)
{
	mac_clear(GmacConfig, GmacPadCrcStrip);
}

void ak_gmac_back_off_limit(uint32_t value)
{
	mac_write(GmacConfig, (mac_read(GmacConfig) & ~GmacBackoffLimit) | value);
}

void ak_gmac_deferral_check_disable(void)
{
	mac_clear(GmacConfig, GmacDeferralCheck);
}

void ak_gmac_select_gmii(void)
{
	mac_clear(GmacConfig, GmacMiiGmii);
}

void ak_gmac_select_mii(void)
{
	mac_set(GmacConfig, GmacSelectMii);
}

void ak_gmac_frame_filter_enable(void)
{
	mac_clear(GmacFrameFilter, GmacFilter);
}

void ak_gmac_set_pass_control(uint32_t passcontrol)
{
	mac_write(GmacFrameFilter,
		  (mac_read(GmacFrameFilter) & ~GmacPassControl) | passcontrol);
}

void ak_gmac_broadcast_enable(void)
{
	mac_clear(GmacFrameFilter, GmacBroadcast);
}

void ak_gmac_broadcast_disable(void)
{
	mac_set(GmacFrameFilter, GmacBroadcastDisable);
}

void ak_gmac_src_addr_filter_disable(void)
{
	mac_clear(GmacFrameFilter, GmacSrcAddrFilter);
}

void ak_gmac_multicast_enable(void)
{
	mac_set(GmacFrameFilter, GmacMulticastFilterOff);
}

void ak_gmac_multicast_disable(void)
{
	mac_clear(GmacFrameFilter, GmacMulticastFilter);
}

void ak_gmac_dst_addr_filter_normal(void)
{
	/* Stock reads the filter register and writes the same value back. */
	mac_write(GmacFrameFilter, mac_read(GmacFrameFilter));
}

void ak_gmac_multicast_hash_filter_enable(void)
{
	mac_set(GmacFrameFilter, GmacMcastHashFilterOn);
}

void ak_gmac_multicast_hash_filter_disable(void)
{
	mac_clear(GmacFrameFilter, GmacMcastHashFilter);
}

void ak_gmac_promisc_disable(void)
{
	mac_clear(GmacFrameFilter, GmacPromiscuousMode);
}

void ak_gmac_promisc_enable(void)
{
	mac_set(GmacFrameFilter, GmacPromiscuousModeOn);
}

void ak_gmac_unicast_hash_filter_disable(void)
{
	mac_clear(GmacFrameFilter, GmacUcastHashFilter);
}

void ak_gmac_unicast_pause_frame_detect_disable(void)
{
	mac_clear(GmacFlowControl, GmacUnicastPauseFrame);
}

void ak_gmac_rx_flow_control_enable(void)
{
	mac_set(GmacFlowControl, GmacRxFlowControlEnable);
}

void ak_gmac_rx_flow_control_disable(void)
{
	mac_clear(GmacFlowControl, GmacRxFlowControl);
}

void ak_gmac_tx_flow_control_enable(void)
{
	mac_set(GmacFlowControl, GmacTxFlowControlEnable);
}

void ak_gmac_tx_flow_control_disable(void)
{
	mac_clear(GmacFlowControl, GmacTxFlowControl);
}

bool ak_gmac_is_desc_owned_by_dma(DmaDesc *desc)
{
	return desc->status >> 31;
}

bool ak_gmac_is_desc_empty(DmaDesc *desc)
{
	return (desc->length & AK_DESC_LEN_MASK) == 0;
}

void ak_gmac_rx_desc_init_chain(DmaDesc *desc)
{
	desc->status = 0;
	desc->length = AK_DESC_CHAIN;
	desc->buffer1 = 0;
	desc->data1 = 0;
}

bool ak_gmac_is_rx_desc_valid(uint32_t status)
{
	return (status & (DescError | DescRxFirst | DescRxLast)) ==
	       (DescRxFirst | DescRxLast);
}

uint32_t ak_gmac_get_rx_desc_frame_length(uint32_t status)
{
	return (status & DescFrameLengthMask) >> DescFrameLengthShift;
}

bool ak_gmac_is_rx_frame_collision(uint32_t status)
{
	return (status >> 6) & 1;
}

bool ak_gmac_is_rx_crc(uint32_t status)
{
	return (status >> 1) & 1;
}

bool ak_gmac_is_frame_dribbling_errors(uint32_t status)
{
	return (status >> 2) & 1;
}

bool ak_gmac_is_rx_frame_length_errors(uint32_t status)
{
	return (status >> 12) & 1;
}

void ak_gmac_tx_desc_init_chain(DmaDesc *desc)
{
	desc->length = AK_DESC_CHAIN;
	desc->buffer1 = 0;
	desc->data1 = 0;
}

void ak_gmac_resume_dma_tx(void)
{
	dma_write(DmaTxPollDemand, 0);
}

void ak_gmac_resume_dma_rx(void)
{
	dma_write(DmaRxPollDemand, 0);
}

bool ak_gmac_is_desc_valid(uint32_t status)
{
	return ((status >> 15) ^ 1) & 1;
}

bool ak_gmac_is_tx_aborted(uint32_t status)
{
	return (status & 0x300) != 0;
}

bool ak_gmac_is_tx_carrier_error(uint32_t status)
{
	return (status & 0xc00) != 0;
}

uint32_t ak_gmac_get_tx_collision_count(uint32_t status)
{
	return (status & 0x78) >> 3;
}

void ak_gmac_pause_control(void)
{
	dma_set(DmaControl, DmaRxFlowCtrlDeact5K | DmaRxFlowCtrlAct4K);
	mac_set(GmacFlowControl,
		GmacPauseTimeMask | GmacTxFlowControlEnable |
		GmacRxFlowControlEnable);
}

void ak_gmac_tx_checksum_offload_ipv4hdr(DmaDesc *desc)
{
	desc->length = (desc->length & ~AK_DESC_CIC_MASK) | AK_DESC_CIC_IPV4HDR;
}

void ak_gmac_tx_checksum_offload_tcponly(DmaDesc *desc)
{
	desc->length = (desc->length & ~AK_DESC_CIC_MASK) | AK_DESC_CIC_TCPONLY;
}

void ak_gmac_clear_interrupt(void)
{
	dma_write(DmaStatus, dma_read(DmaStatus));
}

void ak_gmac_disable_mmc_tx_interrupt(uint32_t mask)
{
	mac_set(GmacMmcIntrMaskTx, mask);
}

void ak_gmac_disable_mmc_rx_interrupt(uint32_t mask)
{
	mac_set(GmacMmcIntrMaskRx, mask);
}

void ak_gmac_disable_mmc_ipc_rx_interrupt(uint32_t mask)
{
	mac_set(0x200, mask);
}

int ak_gmac_set_mdc_clk_div(uint32_t clk_div_val)
{
	mac_write(GmacGmiiAddr,
		  (mac_read(GmacGmiiAddr) & ~GmiiCsrClkMask) |
		  clk_div_val | GmiiWrite | GmiiBusy);
	return 0;
}

uint32_t ak_gmac_get_mdc_clk_div(void)
{
	return mac_read(GmacGmiiAddr) & GmiiCsrClkMask;
}

void ak_gmac_magic_packet_enable(void)
{
	mac_set(GmacPmtCtrlStatus, GmacPmtMagicPktEnable);
}

void ak_gmac_write_wakeup_frame_register(uint32_t *filter_contents)
{
	int i;

	mac_set(GmacPmtCtrlStatus, GmacPmtFrmFilterPtrReset);
	ak_gmac_if->sys_udelay(WAKEUP_WRITE_DELAY_US);
	for (i = 0; i < WAKEUP_REG_LENGTH; i++)
		mac_write(GmacWakeupAddr, filter_contents[i]);
}

void ak_gmac_wakeup_frame_enable(void)
{
	mac_set(GmacPmtCtrlStatus, GmacPmtWakeupFrameEnable);
}

void ak_gmac_power_down_disable(void)
{
	mac_clear(GmacPmtCtrlStatus, GmacPmtPowerDown);
}

void ak_gmac_power_down_enable(void)
{
	mac_set(GmacPmtCtrlStatus, GmacPmtPowerDown);
}
