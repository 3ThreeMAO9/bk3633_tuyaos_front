/**
 * @file tkl_gpio.c
 * @brief This is tkl_gpio file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "gpio.h"
#include "tkl_gpio.h"
#include "BK3633_RegList.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    Pull_Type           pull_mode;
    UINT8_T             irq_mode;
    UINT8_T             irq_rise_fall_stu;   //swich irq_mode(TUYA_GPIO_IRQ_RISE, TUYA_GPIO_IRQ_FALL) when irq_rise_fall_stu is 1 (TUYA_GPIO_IRQ_RISE_FALL)
    TUYA_GPIO_IRQ_CB    irq_cb;
    VOID_T              *arg;
} tkl_gpio_cfg_param_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
tkl_gpio_cfg_param_t tkl_gpio_cfg_param[TUYA_GPIO_NUM_MAX] = {0};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC OPERATE_RET bk_gpio_transform(TUYA_GPIO_NUM_E pin_id, UINT8_T *gpio)
{
    if (pin_id >= TUYA_GPIO_NUM_MAX || gpio == NULL) {
        return OPRT_INVALID_PARM;
    }

    if ((pin_id >= TUYA_GPIO_NUM_0 && pin_id <= TUYA_GPIO_NUM_7) || \
        (pin_id >= TUYA_GPIO_NUM_10 && pin_id <= TUYA_GPIO_NUM_17) || \
        (pin_id >= TUYA_GPIO_NUM_20 && pin_id <= TUYA_GPIO_NUM_27) || \
        (pin_id >= TUYA_GPIO_NUM_30 && pin_id <= TUYA_GPIO_NUM_37)) {
        // P00-07 P10-17 P20-27 P30-37
    } else {
        return OPRT_NOT_SUPPORTED;
    }

    // TUYA_GPIO_NUM_x transfer to beken gpio_id. For example TUYA_GPIO_NUM_10 --> 0x10
   *gpio = (pin_id/10*16 + pin_id%10);
    return OPRT_OK;
}

STATIC TUYA_GPIO_NUM_E tkl_gpio_irq_pin_change_format(UINT32_T pins)
{
    UINT32_T bits = 0;
    UINT8_T port, pin;

    for (UINT32_T idx=0; idx<32; idx++) {
        pins = pins>>1;
        if (pins == 0) {
            break;
        }
        bits++;
    }

    port = bits / 8;
    pin = bits % 8;
    //TY_PRINTF("bits=%d, port=%d pin=%d TUYA_GPIO_NUM_E=%d", bits, port, pin, (port*10 + pin));

    //!< The return pin number is equal to TUYA_GPIO_NUM_E
    return (port*10 + pin);
}

STATIC VOID_T tkl_gpio_irq_handler(UINT32_T pins_irq_state)
{
    if (pins_irq_state == 0) {
        TY_PRINTF("invalid irq value");
        return;
    }

    UINT32_T pin_id = tkl_gpio_irq_pin_change_format(pins_irq_state);

    if (tkl_gpio_cfg_param[pin_id].irq_rise_fall_stu) {
        UINT8_T gpio_id;
        tkl_gpio_cfg_param[pin_id].irq_mode = (tkl_gpio_cfg_param[pin_id].irq_mode == RISE_EDGE)? FALL_EDGE: RISE_EDGE;
        bk_gpio_transform(pin_id, &gpio_id);
        gpio_set_int_mode(gpio_id, tkl_gpio_cfg_param[pin_id].irq_mode);
    }

//    TY_PRINTF("%s, irq_state_reg=[0x%08X], pin_id=[%d, bk_gpio=0x%d]", __func__, pins_irq_state, pin_id, pin_id);

    if (tkl_gpio_cfg_param[pin_id].irq_cb != NULL) {
        if (tkl_gpio_cfg_param[pin_id].arg != NULL) {
            (*tkl_gpio_cfg_param[pin_id].irq_cb)(tkl_gpio_cfg_param[pin_id].arg);
        } else {
            (*tkl_gpio_cfg_param[pin_id].irq_cb)((VOID_T *)pin_id);
        }
    }
}

OPERATE_RET tkl_gpio_init(TUYA_GPIO_NUM_E pin_id, CONST TUYA_GPIO_BASE_CFG_T *cfg)
{
    OPERATE_RET ret = OPRT_OK;
    UINT8_T gpio_id;

    if (cfg == NULL) {
        return OPRT_INVALID_PARM;
    } else if (bk_gpio_transform(pin_id, &gpio_id)) {
        return OPRT_INVALID_PARM;
    }

    // direct
    if (cfg->direct == TUYA_GPIO_INPUT) {
        // input mode
        if (cfg->mode == TUYA_GPIO_PULLUP) {
            tkl_gpio_cfg_param[pin_id].pull_mode = PULL_HIGH;
        } else if (cfg->mode == TUYA_GPIO_PULLDOWN) {
            tkl_gpio_cfg_param[pin_id].pull_mode = PULL_LOW;
        } else if (cfg->mode == TUYA_GPIO_FLOATING) {
            tkl_gpio_cfg_param[pin_id].pull_mode = PULL_NONE;
        } else {
            return OPRT_NOT_SUPPORTED;
        }

        gpio_config(gpio_id, INPUT, tkl_gpio_cfg_param[pin_id].pull_mode);
    } else if (cfg->direct == TUYA_GPIO_OUTPUT) {
        // output mode
        if (cfg->mode == TUYA_GPIO_PUSH_PULL || cfg->mode == TUYA_GPIO_OPENDRAIN_PULLUP) {
            gpio_config(gpio_id, OUTPUT, PULL_HIGH);
            gpio_set(gpio_id, cfg->level);
        } else if (cfg->mode == TUYA_GPIO_OPENDRAIN) {
            gpio_config(gpio_id, OUTPUT, PULL_NONE);
            gpio_set(gpio_id, cfg->level);
        } else {
            return OPRT_NOT_SUPPORTED;
        }
    } else {
        return OPRT_NOT_SUPPORTED;
    }

    TY_PRINTF("%s, pin_id=[%d->0x%02x], direct=[%s] mode=[%d]", __func__, pin_id, gpio_id, (cfg->direct? "output":"input"), cfg->mode);
    return ret;
}

OPERATE_RET tkl_gpio_deinit(TUYA_GPIO_NUM_E pin_id)
{
    UINT8_T gpio_id;

    if (bk_gpio_transform(pin_id, &gpio_id)) {
        return OPRT_INVALID_PARM;
    }

    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_gpio_write(TUYA_GPIO_NUM_E pin_id, TUYA_GPIO_LEVEL_E level)
{
    UINT8_T gpio_id;

    if (bk_gpio_transform(pin_id, &gpio_id)) {
        return OPRT_INVALID_PARM;
    } else if ((TUYA_GPIO_LEVEL_LOW != level) && (TUYA_GPIO_LEVEL_HIGH != level)) {
        return OPRT_INVALID_PARM;
    }

    gpio_set(gpio_id, level);
    //TY_PRINTF("%s, pin_id=[%d->0x%02x], level=[%d]", __func__, pin_id, gpio_id, level);
    return OPRT_OK;
}

OPERATE_RET tkl_gpio_read(TUYA_GPIO_NUM_E pin_id, TUYA_GPIO_LEVEL_E *level)
{
    UINT8_T gpio_id;

    if (bk_gpio_transform(pin_id, &gpio_id)) {
        return OPRT_INVALID_PARM;
    }

    UINT8_T pin_level = gpio_get_input(gpio_id);
    if (level != NULL) {
        *level = pin_level;
    }

    //TY_PRINTF("%s, pin_level=%d", __func__, pin_level);
    return OPRT_OK;
}

OPERATE_RET tkl_gpio_irq_init(TUYA_GPIO_NUM_E pin_id, CONST TUYA_GPIO_IRQ_T *cfg)
{
    UINT8_T gpio_id;
    int_mode irq_mode;

    if (bk_gpio_transform(pin_id, &gpio_id)) {
        return OPRT_INVALID_PARM;
    }

    if (cfg == NULL) {
        return OPRT_INVALID_PARM;
    }

    if (cfg->mode == TUYA_GPIO_IRQ_RISE) {
       irq_mode = RISE_EDGE;
    } else if (cfg->mode == TUYA_GPIO_IRQ_FALL) {
       irq_mode = FALL_EDGE;
    } else if (cfg->mode == TUYA_GPIO_IRQ_LOW) {
       irq_mode = VOLTAGE_LOW;
    } else if (cfg->mode == TUYA_GPIO_IRQ_HIGH) {
       irq_mode = VOLTAGE_HIGHT;
    } else if (cfg->mode == TUYA_GPIO_IRQ_RISE_FALL) {
        //!< @notice don't support RISE_FALL edge
        tkl_gpio_cfg_param[pin_id].irq_rise_fall_stu = 1;

#if 0
        Pull_Type pull_mode = tkl_gpio_cfg_param[pin_id].pull_mode;

        if (pull_mode == PULL_HIGH) {
            irq_mode = FALL_EDGE; //!< set to FALLING edge.
        } else if (pull_mode == PULL_LOW) {
            irq_mode = RISE_EDGE; //!< set to RISING edge.
        } else {
            irq_mode = FALL_EDGE; //!< default set to FALLING edge.
        }
#else
        irq_mode = (gpio_get_input(gpio_id) == 0)? RISE_EDGE: FALL_EDGE;
#endif
    } else {
        return OPRT_NOT_SUPPORTED;
    }

    tkl_gpio_cfg_param[pin_id].irq_mode = irq_mode;
    tkl_gpio_cfg_param[pin_id].irq_cb = cfg->cb;
    tkl_gpio_cfg_param[pin_id].arg = cfg->arg;

    gpio_set_int_mode(gpio_id, irq_mode);
    gpio_cb_register(tkl_gpio_irq_handler);
    setf_SYS_Reg0x10_int_aon_gpio_en;

    TY_PRINTF("%s, mode=[%d %d]", __func__, cfg->mode, irq_mode);
    return OPRT_OK;
}

OPERATE_RET tkl_gpio_irq_enable(TUYA_GPIO_NUM_E pin_id)
{
    UINT8_T gpio_id;
    if (bk_gpio_transform(pin_id, &gpio_id)) {
        return OPRT_INVALID_PARM;
    }

    UINT8_T port = ((gpio_id&0xf0)>>4);
    UINT8_T pin = (gpio_id&0xf);

    REG_GPIO_WUATOD_ENABLE |= (1<<(port*8+pin));
    REG_GPIO_WUATOD_STATUS |= (1<<(port*8+pin));
    return OPRT_OK;
}

OPERATE_RET tkl_gpio_irq_disable(TUYA_GPIO_NUM_E pin_id)
{
    UINT8_T gpio_id;
    if (bk_gpio_transform(pin_id, &gpio_id)) {
        return OPRT_INVALID_PARM;
    }

    UINT8_T port = ((gpio_id&0xf0)>>4);
    UINT8_T pin = (gpio_id&0xf);

    REG_GPIO_WUATOD_ENABLE &= ~(1<<(port*8+pin));
    REG_GPIO_WUATOD_STATUS &= ~(1<<(port*8+pin));
    return OPRT_OK;
}

