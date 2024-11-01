#include "dwc3.h"
#include "usb_config.h"
#include "usyscall.h"


void dwc3_of_parse(struct dwc3 *dwc)
{
    uint8_t lpm_nyet_threshold;
    uint8_t tx_de_emphasis;
    uint8_t hird_threshold;

    /* default to highest possible threshold */
    lpm_nyet_threshold = 0xff;

    /* default to -3.5dB de-emphasis */
    tx_de_emphasis = 1;

    /*
     * default to assert utmi_sleep_n and use maximum allowed HIRD
     * threshold value of 0b1100
     */
    hird_threshold = 12;

    dwc->hsphy_mode = usb_get_phy_mode(dwc->id);

    /* xiuos: The parameters are updated according to the dts of RK3568 */
    dwc->has_lpm_erratum = 0;
    lpm_nyet_threshold = lpm_nyet_threshold;
    dwc->is_utmi_l1_suspend = 0;
    hird_threshold = hird_threshold;
    dwc->disable_scramble_quirk = 0;
    dwc->u2exit_lfps_quirk = 0;
    dwc->u2ss_inp3_quirk = 0;
    dwc->req_p1p2p3_quirk = 0;
    dwc->del_p1p2p3_quirk = 0;
    dwc->del_phy_power_chg_quirk = 0;
    dwc->lfps_filter_quirk = 0;
    dwc->rx_detect_poll_quirk = 0;
    dwc->dis_u3_susphy_quirk = 0;
    dwc->dis_u2_susphy_quirk = 0;
    dwc->dis_enblslpm_quirk = 1;
    dwc->dis_u2_freeclk_exists_quirk = 1;
    dwc->tx_de_emphasis_quirk = 0;
    tx_de_emphasis = tx_de_emphasis;

    dwc->lpm_nyet_threshold = lpm_nyet_threshold;
    dwc->tx_de_emphasis = tx_de_emphasis;

    dwc->hird_threshold = hird_threshold
        | (dwc->is_utmi_l1_suspend << 4);
}



int dwc3_host_init(struct dwc3 *dwc){
    return 0;
}



enum usb_phy_interface usb_get_phy_mode(uint32_t id){
    return USBPHY_INTERFACE_MODE_UTMIW;
}



int dwc3_setup_phy(void *dev, struct phy **array, int *num_phys){
    return 0;
}



void dwc3_cache_hwparams(struct dwc3 *dwc)
{
    struct dwc3_hwparams    *parms = &dwc->hwparams;

    parms->hwparams0 = dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS0);
    parms->hwparams1 = dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS1);
    parms->hwparams2 = dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS2);
    parms->hwparams3 = dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS3);
    parms->hwparams4 = dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS4);
    parms->hwparams5 = dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS5);
    parms->hwparams6 = dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS6);
    parms->hwparams7 = dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS7);
    parms->hwparams8 = dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS8);
}



/**
 * dwc3_core_init - Low-level initialization of DWC3 Core
 * @dwc: Pointer to our controller context structure
 *
 * Returns 0 on success otherwise negative errno.
 */
int dwc3_core_init(struct dwc3 *dwc)
{
    unsigned long       timeout;
    uint32_t         hwparams4 = dwc->hwparams.hwparams4;
    uint32_t         reg;
    int         ret;

    reg = dwc3_readl(dwc->regs_vir, DWC3_GSNPSID);
    /* This should read as U3 followed by revision number */
    if ((reg & DWC3_GSNPSID_MASK) != 0x55330000) {
        USB_LOG_ERR("this is not a DesignWare USB3 DRD Core\n");
        ret = -ENODEV;
        goto err0;
    }
    dwc->revision = reg;
    USB_LOG_DBG("%s dwc revision=%08x\n", __func__, dwc->revision);

    /* Handle USB2.0-only core configuration */
    if (DWC3_GHWPARAMS3_SSPHY_IFC(dwc->hwparams.hwparams3) ==
            DWC3_GHWPARAMS3_SSPHY_IFC_DIS) {
        if (dwc->maximum_speed == USB_SPEED_SUPER)
            dwc->maximum_speed = USB_SPEED_HIGH;
    }

    /* issue device SoftReset too */
    timeout = 5000;
    dwc3_writel(dwc->regs_vir, DWC3_DCTL, DWC3_DCTL_CSFTRST);
    while (timeout--) {
        reg = dwc3_readl(dwc->regs_vir, DWC3_DCTL);
        if (!(reg & DWC3_DCTL_CSFTRST))
            break;
    };

    if (!timeout) {
        USB_LOG_ERR("Reset Timed Out\n");
        ret = -ETIMEDOUT;
        goto err0;
    }

    ret = dwc3_core_soft_reset(dwc);
    if (ret)
        goto err0;

    if (dwc->revision >= DWC3_REVISION_250A) {
        reg = dwc3_readl(dwc->regs_vir, DWC3_GUCTL1);

        if (dwc->maximum_speed == USB_SPEED_HIGH ||
            dwc->maximum_speed == USB_SPEED_FULL)
            reg |= DWC3_GUCTL1_DEV_FORCE_20_CLK_FOR_30_CLK;

        dwc3_writel(dwc->regs_vir, DWC3_GUCTL1, reg);
    }

    reg = dwc3_readl(dwc->regs_vir, DWC3_GCTL);
    reg &= ~DWC3_GCTL_SCALEDOWN_MASK;

    switch (DWC3_GHWPARAMS1_EN_PWROPT(dwc->hwparams.hwparams1)) {
    case DWC3_GHWPARAMS1_EN_PWROPT_CLK:
        /**
         * WORKAROUND: DWC3 revisions between 2.10a and 2.50a have an
         * issue which would cause xHCI compliance tests to fail.
         *
         * Because of that we cannot enable clock gating on such
         * configurations.
         *
         * Refers to:
         *
         * STAR#9000588375: Clock Gating, SOF Issues when ref_clk-Based
         * SOF/ITP Mode Used
         */
        if ((dwc->dr_mode == USB_DR_MODE_HOST ||
                dwc->dr_mode == USB_DR_MODE_OTG) &&
                (dwc->revision >= DWC3_REVISION_210A &&
                dwc->revision <= DWC3_REVISION_250A))
            reg |= DWC3_GCTL_DSBLCLKGTNG | DWC3_GCTL_SOFITPSYNC;
        else
            reg &= ~DWC3_GCTL_DSBLCLKGTNG;
        break;
    case DWC3_GHWPARAMS1_EN_PWROPT_HIB:
        /* enable hibernation here */
        dwc->nr_scratch = DWC3_GHWPARAMS4_HIBER_SCRATCHBUFS(hwparams4);

        /*
         * REVISIT Enabling this bit so that host-mode hibernation
         * will work. Device-mode hibernation is not yet implemented.
         */
        reg |= DWC3_GCTL_GBLHIBERNATIONEN;
        break;
    default:
        USB_LOG_DBG("No power optimization available\n");
    }

    /* check if current dwc3 is on simulation board */
    if (dwc->hwparams.hwparams6 & DWC3_GHWPARAMS6_EN_FPGA) {
        USB_LOG_DBG("it is on FPGA board\n");
        dwc->is_fpga = true;
    }

    if(dwc->disable_scramble_quirk && !dwc->is_fpga)
        USB_LOG_WRN("disable_scramble cannot be used on non-FPGA builds\n");

    if (dwc->disable_scramble_quirk && dwc->is_fpga)
        reg |= DWC3_GCTL_DISSCRAMBLE;
    else
        reg &= ~DWC3_GCTL_DISSCRAMBLE;

    if (dwc->u2exit_lfps_quirk)
        reg |= DWC3_GCTL_U2EXIT_LFPS;

    /*
     * WORKAROUND: DWC3 revisions <1.90a have a bug
     * where the device can fail to connect at SuperSpeed
     * and falls back to high-speed mode which causes
     * the device to enter a Connect/Disconnect loop
     */
    if (dwc->revision < DWC3_REVISION_190A)
        reg |= DWC3_GCTL_U2RSTECN;

    dwc3_core_num_eps(dwc);

    dwc3_writel(dwc->regs_vir, DWC3_GCTL, reg);

    dwc3_phy_setup(dwc);

    ret = dwc3_alloc_scratch_buffers(dwc);
    if (ret)
        goto err0;

    ret = dwc3_setup_scratch_buffers(dwc);
    if (ret)
        goto err1;

    return 0;

err1:
    dwc3_free_scratch_buffers(dwc);

err0:
    return ret;
}


void dwc3_core_exit(struct dwc3 *dwc){
}



/**
 * dwc3_core_soft_reset - Issues core soft reset and PHY reset
 * @dwc: pointer to our context structure
 */
int dwc3_core_soft_reset(struct dwc3 *dwc)
{
    uint32_t     reg;

    /* Before Resetting PHY, put Core in Reset */
    reg = dwc3_readl(dwc->regs_vir, DWC3_GCTL);
    reg |= DWC3_GCTL_CORESOFTRESET;
    dwc3_writel(dwc->regs_vir, DWC3_GCTL, reg);

    /* Assert USB3 PHY reset */
    reg = dwc3_readl(dwc->regs_vir, DWC3_GUSB3PIPECTL(0));
    reg |= DWC3_GUSB3PIPECTL_PHYSOFTRST;
    dwc3_writel(dwc->regs_vir, DWC3_GUSB3PIPECTL(0), reg);

    /* Assert USB2 PHY reset */
    reg = dwc3_readl(dwc->regs_vir, DWC3_GUSB2PHYCFG(0));
    reg |= DWC3_GUSB2PHYCFG_PHYSOFTRST;
    dwc3_writel(dwc->regs_vir, DWC3_GUSB2PHYCFG(0), reg);

    usb_osal_msleep(100);

    /* Clear USB3 PHY reset */
    reg = dwc3_readl(dwc->regs_vir, DWC3_GUSB3PIPECTL(0));
    reg &= ~DWC3_GUSB3PIPECTL_PHYSOFTRST;
    dwc3_writel(dwc->regs_vir, DWC3_GUSB3PIPECTL(0), reg);

    /* Clear USB2 PHY reset */
    reg = dwc3_readl(dwc->regs_vir, DWC3_GUSB2PHYCFG(0));
    reg &= ~DWC3_GUSB2PHYCFG_PHYSOFTRST;
    dwc3_writel(dwc->regs_vir, DWC3_GUSB2PHYCFG(0), reg);

    usb_osal_msleep(100);

    /* After PHYs are stable we can take Core out of reset state */
    reg = dwc3_readl(dwc->regs_vir, DWC3_GCTL);
    reg &= ~DWC3_GCTL_CORESOFTRESET;
    dwc3_writel(dwc->regs_vir, DWC3_GCTL, reg);

    return 0;
}


void dwc3_core_num_eps(struct dwc3 *dwc)
{
    struct dwc3_hwparams    *parms = &dwc->hwparams;

    dwc->num_in_eps = DWC3_NUM_IN_EPS(parms);
    dwc->num_out_eps = DWC3_NUM_EPS(parms) - dwc->num_in_eps;

    USB_LOG_DBG("found %d IN and %d OUT endpoints\n",
            dwc->num_in_eps, dwc->num_out_eps);
}


void dwc3_phy_setup(struct dwc3 *dwc)
{
    uint32_t reg;

    reg = dwc3_readl(dwc->regs_vir, DWC3_GUSB3PIPECTL(0));

    /*
     * Above 1.94a, it is recommended to set DWC3_GUSB3PIPECTL_SUSPHY
     * to '0' during coreConsultant configuration. So default value
     * will be '0' when the core is reset. Application needs to set it
     * to '1' after the core initialization is completed.
     */
    if (dwc->revision > DWC3_REVISION_194A)
        reg |= DWC3_GUSB3PIPECTL_SUSPHY;

    if (dwc->u2ss_inp3_quirk)
        reg |= DWC3_GUSB3PIPECTL_U2SSINP3OK;

    if (dwc->req_p1p2p3_quirk)
        reg |= DWC3_GUSB3PIPECTL_REQP1P2P3;

    if (dwc->del_p1p2p3_quirk)
        reg |= DWC3_GUSB3PIPECTL_DEP1P2P3_EN;

    if (dwc->del_phy_power_chg_quirk)
        reg |= DWC3_GUSB3PIPECTL_DEPOCHANGE;

    if (dwc->lfps_filter_quirk)
        reg |= DWC3_GUSB3PIPECTL_LFPSFILT;

    if (dwc->rx_detect_poll_quirk)
        reg |= DWC3_GUSB3PIPECTL_RX_DETOPOLL;

    if (dwc->tx_de_emphasis_quirk)
        reg |= DWC3_GUSB3PIPECTL_TX_DEEPH(dwc->tx_de_emphasis);

    /*
     * RK3568 uboot: For some Rokchip SoCs like RK3588, if the USB3 PHY is suspended
     * in U-Boot would cause the PHY initialize abortively in Linux Kernel,
     * so disable the DWC3_GUSB3PIPECTL_SUSPHY feature here to fix it.
     */
    /*if (dwc->dis_u3_susphy_quirk || CONFIG_IS_ENABLED(ARCH_ROCKCHIP))
        reg &= ~DWC3_GUSB3PIPECTL_SUSPHY;*/
    /*
     * Linux: Similarly for DRD controllers, GUSB3PIPECTL.SUSPENDENABLE must be
     * cleared after power-on reset, and it can be set after core
     * initialization.
     */
    reg &= ~DWC3_GUSB3PIPECTL_SUSPHY;

    dwc3_writel(dwc->regs_vir, DWC3_GUSB3PIPECTL(0), reg);

    dwc3_hsphy_mode_setup(dwc);

    usb_osal_msleep(100);

    reg = dwc3_readl(dwc->regs_vir, DWC3_GUSB2PHYCFG(0));

    /*
     * Above 1.94a, it is recommended to set DWC3_GUSB2PHYCFG_SUSPHY to
     * '0' during coreConsultant configuration. So default value will
     * be '0' when the core is reset. Application needs to set it to
     * '1' after the core initialization is completed.
     */
    if (dwc->revision > DWC3_REVISION_194A)
        reg |= DWC3_GUSB2PHYCFG_SUSPHY;

    if (dwc->dis_u2_susphy_quirk)
        reg &= ~DWC3_GUSB2PHYCFG_SUSPHY;

    if (dwc->dis_enblslpm_quirk)
        reg &= ~DWC3_GUSB2PHYCFG_ENBLSLPM;

    if (dwc->dis_u2_freeclk_exists_quirk)
        reg &= ~DWC3_GUSB2PHYCFG_U2_FREECLK_EXISTS;

    if (dwc->usb2_phyif_utmi_width == 16) {
        reg &= ~(DWC3_GUSB2PHYCFG_PHYIF_MASK |
            DWC3_GUSB2PHYCFG_USBTRDTIM_MASK);
        reg |= DWC3_GUSB2PHYCFG_USBTRDTIM(USBTRDTIM_UTMI_16_BIT);
        reg |= DWC3_GUSB2PHYCFG_PHYIF(UTMI_PHYIF_16_BIT);
    }
    dwc3_writel(dwc->regs_vir, DWC3_GUSB2PHYCFG(0), reg);

    usb_osal_msleep(100);
}


void dwc3_hsphy_mode_setup(struct dwc3 *dwc)
{
    enum usb_phy_interface hsphy_mode = dwc->hsphy_mode;
    uint32_t reg;

    /* Set dwc3 usb2 phy config */
    reg = dwc3_readl(dwc->regs_vir, DWC3_GUSB2PHYCFG(0));

    switch (hsphy_mode) {
    case USBPHY_INTERFACE_MODE_UTMI:
        reg &= ~(DWC3_GUSB2PHYCFG_PHYIF_MASK |
            DWC3_GUSB2PHYCFG_USBTRDTIM_MASK);
        reg |= DWC3_GUSB2PHYCFG_PHYIF(UTMI_PHYIF_8_BIT) |
            DWC3_GUSB2PHYCFG_USBTRDTIM(USBTRDTIM_UTMI_8_BIT);
        break;
    case USBPHY_INTERFACE_MODE_UTMIW:
        reg &= ~(DWC3_GUSB2PHYCFG_PHYIF_MASK |
            DWC3_GUSB2PHYCFG_USBTRDTIM_MASK);
        reg |= DWC3_GUSB2PHYCFG_PHYIF(UTMI_PHYIF_16_BIT) |
            DWC3_GUSB2PHYCFG_USBTRDTIM(USBTRDTIM_UTMI_16_BIT);
        break;
    default:
        break;
    }

	dwc3_writel(dwc->regs_vir, DWC3_GUSB2PHYCFG(0), reg);
}


int dwc3_alloc_scratch_buffers(struct dwc3 *dwc){
    uint32_t len;
    uintptr_t phy_addr, vir_addr;
    int ret;

    if (!dwc->has_hibernation)
        return 0;

    if (!dwc->nr_scratch)
        return 0;

    len = dwc->nr_scratch * DWC3_SCRATCHBUF_SIZE;

    vir_addr = USB_MEM_VIRADDR_ALLOC;
    phy_addr = 0;
    dwc->scratchbuf = (void *)vir_addr;

    ret = naive_mmap(&vir_addr, &phy_addr, len, true);
    
    if(ret != 0){
        USB_LOG_ERR("could not allocate DWC3 scratch buffers!\n");
        ret = -ENOMEM;
    }

    
    dwc->scratch_addr = phy_addr;

    return ret;
}



int dwc3_setup_scratch_buffers(struct dwc3 *dwc){
    uint32_t param;
    int ret;

    if (!dwc->has_hibernation)
        return 0;

    if (!dwc->nr_scratch)
        return 0;

    param = lower_32_bits(dwc->scratch_addr);

    ret = dwc3_send_gadget_generic_command(dwc,
            DWC3_DGCMD_SET_SCRATCHPAD_ADDR_LO, param);

    if(ret != 0)
        goto err_cmd;

    param = upper_32_bits(dwc->scratch_addr);

    ret = dwc3_send_gadget_generic_command(dwc,
            DWC3_DGCMD_SET_SCRATCHPAD_ADDR_HI, param);

    if(ret != 0)
        goto err_cmd;

    return ret;

err_cmd:
    return ret;
}


void dwc3_free_scratch_buffers(struct dwc3 *dwc){
}


int dwc3_alloc_event_buffers(struct dwc3 *dwc, uint32_t length){
    int			num;
    int			i;

    num = DWC3_NUM_INT(dwc->hwparams.hwparams1);
    dwc->num_event_buffers = num;

    dwc->ev_buffs = usb_malloc(num * sizeof(*dwc->ev_buffs));

    if (!dwc->ev_buffs)
        return -ENOMEM;

    for (i = 0; i < num; i++) {
        struct dwc3_event_buffer	*evt;
        evt = dwc3_alloc_one_event_buffer(dwc, length);

        if(evt == NULL){
            goto err_alloc_evt;
		}
        dwc->ev_buffs[i] = evt;
	}

    return 0;

err_alloc_evt:
    i = i - 1;
    for(; i >= 0; i--){
        usb_free(dwc->ev_buffs[i]);
	}

    return -ENOMEM;
}


struct dwc3_event_buffer *dwc3_alloc_one_event_buffer(struct dwc3 *dwc, unsigned length){
    struct dwc3_event_buffer	*evt;
    uintptr_t phy_addr, vir_addr;
    int ret;

    evt = usb_malloc(sizeof(*evt));

    if(evt == NULL){
        return NULL;
	}

    evt->dwc	= dwc;
    evt->length	= length;

    vir_addr = USB_MEM_VIRADDR_ALLOC;
    phy_addr = 0;
    evt->buf = (void *)vir_addr;

    ret = naive_mmap(&vir_addr, &phy_addr, length, true);
    
    if(ret != 0){
        USB_LOG_ERR("could not allocate DWC3 event buffers!\n");
        goto err_evt;
    }

    evt->dma = phy_addr;
    
    return evt;

err_evt:
    usb_free(evt);
    return NULL;
}


void dwc3_free_event_buffers(struct dwc3 *dwc){
}



int dwc3_event_buffers_setup(struct dwc3 *dwc){
    struct dwc3_event_buffer	*evt;
    int				n;

    for (n = 0; n < dwc->num_event_buffers; n++) {
        evt = dwc->ev_buffs[n];

        evt->lpos = 0;

        dwc3_writel(dwc->regs_vir, DWC3_GEVNTADRLO(n),
                lower_32_bits(evt->dma));
        dwc3_writel(dwc->regs_vir, DWC3_GEVNTADRHI(n),
                upper_32_bits(evt->dma));
        dwc3_writel(dwc->regs_vir, DWC3_GEVNTSIZ(n),
                DWC3_GEVNTSIZ_SIZE(evt->length));
        dwc3_writel(dwc->regs_vir, DWC3_GEVNTCOUNT(n), 0);
	}

    return 0;
}


void dwc3_event_buffers_cleanup(struct dwc3 *dwc){
}



int dwc3_core_init_mode(struct dwc3 *dwc)
{
    int ret;

    switch (dwc->dr_mode) {
    case USB_DR_MODE_HOST:
        dwc3_set_mode(dwc, DWC3_GCTL_PRTCAP_HOST);
        ret = dwc3_host_init(dwc);
        if (ret) {
            USB_LOG_ERR("failed to initialize host\n");
            return ret;
        }
        break;
    default:
        USB_LOG_ERR("Unsupported mode of operation %d\n", dwc->dr_mode);
        return -EINVAL;
    }

    return 0;
}


void dwc3_set_mode(struct dwc3 *dwc, uint32_t mode)
{
    uint32_t reg;

    reg = dwc3_readl(dwc->regs_vir, DWC3_GCTL);
    reg &= ~(DWC3_GCTL_PRTCAPDIR(DWC3_GCTL_PRTCAP_OTG));
    reg |= DWC3_GCTL_PRTCAPDIR(mode);
    dwc3_writel(dwc->regs_vir, DWC3_GCTL, reg);
}


int dwc3_init(struct dwc3 *dwc)
{
    int ret;

    dwc3_cache_hwparams(dwc);

    ret = dwc3_alloc_event_buffers(dwc, DWC3_EVENT_BUFFERS_SIZE);
    if (ret) {
        USB_LOG_ERR("failed to allocate event buffers\n");
        return -ENOMEM;
    }

    ret = dwc3_core_init(dwc);
    if (ret) {
        USB_LOG_ERR("failed to initialize core\n");
        goto core_fail;
    }

    ret = dwc3_event_buffers_setup(dwc);
    if (ret) {
        USB_LOG_ERR("failed to setup event buffers\n");
        goto event_fail;
    }

    ret = dwc3_core_init_mode(dwc);
    if (ret)
        goto mode_fail;

    dwc3_dump(dwc);

    return 0;

mode_fail:
    dwc3_event_buffers_cleanup(dwc);

event_fail:
    dwc3_core_exit(dwc);

core_fail:
    dwc3_free_event_buffers(dwc);

    return ret;
}




int dwc3_send_gadget_generic_command(struct dwc3 *dwc, unsigned cmd, uint32_t param){
    uint32_t        timeout = 500;
    uint32_t        reg;

    dwc3_writel(dwc->regs_vir, DWC3_DGCMDPAR, param);
    dwc3_writel(dwc->regs_vir, DWC3_DGCMD, cmd | DWC3_DGCMD_CMDACT);

    do {
        reg = dwc3_readl(dwc->regs_vir, DWC3_DGCMD);

        if(!(reg & DWC3_DGCMD_CMDACT)){
            return 0;
        }
        
        timeout--;
        usb_osal_msleep(1);

        if(!timeout)
            return -1;
    }while(1);

    return 0;
}

void dwc3_dump(struct dwc3 *dwc)
{
    USB_LOG_DBG("%s regs=%08lx regs_vir=%08lx\n", __func__, dwc->regs, dwc->regs_vir );

    USB_LOG_DBG("%04x: %08x\n", DWC3_GSBUSCFG0, dwc3_readl(dwc->regs_vir, DWC3_GSBUSCFG0) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GCTL, dwc3_readl(dwc->regs_vir, DWC3_GCTL) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GUCTL1, dwc3_readl(dwc->regs_vir, DWC3_GUCTL1) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GSNPSID, dwc3_readl(dwc->regs_vir, DWC3_GSNPSID) );

    USB_LOG_DBG("%04x: %08x\n", DWC3_GHWPARAMS0, dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS0) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GHWPARAMS1, dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS1) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GHWPARAMS2, dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS2) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GHWPARAMS3, dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS3) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GHWPARAMS4, dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS4) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GHWPARAMS5, dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS5) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GHWPARAMS6, dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS6) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GHWPARAMS7, dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS7) );

    USB_LOG_DBG("%04x: %08x\n", DWC3_GUSB2PHYCFG(0), dwc3_readl(dwc->regs_vir, DWC3_GUSB2PHYCFG(0)) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GUSB3PIPECTL(0), dwc3_readl(dwc->regs_vir, DWC3_GUSB3PIPECTL(0)) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GEVNTADRLO(0), dwc3_readl(dwc->regs_vir, DWC3_GEVNTADRLO(0)) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_GEVNTADRHI(0), dwc3_readl(dwc->regs_vir, DWC3_GEVNTADRHI(0)) );

    USB_LOG_DBG("%04x: %08x\n", DWC3_GHWPARAMS8, dwc3_readl(dwc->regs_vir, DWC3_GHWPARAMS8) );

    USB_LOG_DBG("%04x: %08x\n", DWC3_DCTL, dwc3_readl(dwc->regs_vir, DWC3_DCTL) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_DGCMDPAR, dwc3_readl(dwc->regs_vir, DWC3_DGCMDPAR) );
    USB_LOG_DBG("%04x: %08x\n", DWC3_DGCMD, dwc3_readl(dwc->regs_vir, DWC3_DGCMD) );
}

