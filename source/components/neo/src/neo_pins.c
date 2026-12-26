// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      neo_pins.c
//      Purpose :   The UEXT connector's pins : as they are, I2C, SPI and the serial port
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The board's UEXT is wired as the Neo6502's is, but to other GPIOs :
//
//          Pin                 3   4   5   6   7   8   9   10
//          What                TX  RX  SCL SDA IN  OUT CLK CS
//          The Neo6502's GPIO  28  29  23  22  24  27  26  25
//          Here                37  38  23  22  54  53  4   5
//
//      Only pin 8 can be read as an analogue input : the Neo6502's others are on GPIOs that have none here. Making a
//      pin an input or output takes it from what had it, so that is set up again when it is next wanted. A PC has no
//      pins : what uses them fails.
//

#include "common_module.h"
#include "neo_module.h"

#ifdef RUNTIME

bool PINSetDirection(int gpio,PINTYPE type) { return false; }
bool PINWrite(int gpio,bool isHigh) { return false; }
bool PINRead(int gpio) { return false; }
int PINReadAnalogue(int gpio) { return 0; }
bool PINReadI2C(uint8_t device,uint8_t *data,int size) { return false; }
bool PINWriteI2C(uint8_t device,const uint8_t *data,int size) { return false; }
bool PINReadSPI(uint8_t *data,int size) { return false; }
bool PINWriteSPI(const uint8_t *data,int size) { return false; }
void PINSetSerial(int baud) { COMUartSetup(baud,8,0); }

#else

#include <string.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "driver/uart.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

#define FIRST_GPIO      (22)
#define PIN_TX          (37)
#define PIN_RX          (38)
#define PIN_SCL         (23)
#define PIN_SDA         (22)
#define PIN_IN          (54)
#define PIN_OUT         (53)
#define PIN_CLOCK       (4)
#define PIN_SELECT      (5)
#define I2C_BUS         (0)                                                         // The display and sound are on 1.
#define I2C_HZ          (100000)
#define SPI_HZ          (1000000)
#define SPI_MOST        (64)                                                        // At once, without DMA

static const int8_t pins[8] = { PIN_SDA,PIN_SCL,PIN_IN,PIN_SELECT,PIN_CLOCK,PIN_OUT,PIN_TX,PIN_RX }; // From the Neo6502's 22
static bool isI2CReady = false,isSPIReady = false,isSerialReady = false;
static i2c_master_bus_handle_t i2c = NULL;
static i2c_master_dev_handle_t i2cDevice = NULL;
static int i2cAddress = -1;
static spi_device_handle_t spi = NULL;
static adc_oneshot_unit_handle_t adc = NULL;

static int _Pin(int gpio) { return (gpio >= FIRST_GPIO && gpio < FIRST_GPIO + 8) ? pins[gpio - FIRST_GPIO] : -1; }

// *******************************************************************************************
//
//                                      As they are
//
// *******************************************************************************************

bool PINSetDirection(int gpio,PINTYPE type) {
    const int pin = _Pin(gpio);
    if (pin < 0) return false;
    if (pin == PIN_TX || pin == PIN_RX) isSerialReady = false;
    else if (pin == PIN_SDA || pin == PIN_SCL) isI2CReady = false;
    else isSPIReady = false;
    gpio_reset_pin(pin);
    gpio_set_pull_mode(pin,GPIO_FLOATING);
    if (type != PIN_ANALOGUE) return gpio_set_direction(pin,(type == PIN_OUTPUT) ? GPIO_MODE_OUTPUT : GPIO_MODE_INPUT) == ESP_OK;
    adc_unit_t unit;
    adc_channel_t channel;
    if (adc_oneshot_io_to_channel(pin,&unit,&channel) != ESP_OK || unit != ADC_UNIT_2) return false;
    const adc_oneshot_unit_init_cfg_t config = { .unit_id = ADC_UNIT_2 };
    if (adc == NULL && adc_oneshot_new_unit(&config,&adc) != ESP_OK) return false;
    const adc_oneshot_chan_cfg_t range = { .atten = ADC_ATTEN_DB_12,.bitwidth = ADC_BITWIDTH_12 };
    return adc_oneshot_config_channel(adc,channel,&range) == ESP_OK;
}

bool PINWrite(int gpio,bool isHigh) { return _Pin(gpio) >= 0 && gpio_set_level(_Pin(gpio),isHigh) == ESP_OK; }
bool PINRead(int gpio) { return _Pin(gpio) >= 0 && gpio_get_level(_Pin(gpio)) != 0; }

int PINReadAnalogue(int gpio) {
    adc_unit_t unit;
    adc_channel_t channel;
    int level = 0;
    if (_Pin(gpio) < 0 || adc == NULL || adc_oneshot_io_to_channel(_Pin(gpio),&unit,&channel) != ESP_OK || unit != ADC_UNIT_2) return 0;
    return (adc_oneshot_read(adc,channel,&level) == ESP_OK) ? level : 0;
}

// *******************************************************************************************
//
//                                          I2C
//
// *******************************************************************************************

static void _ForgetDevice(void) {
    if (i2cDevice != NULL) i2c_master_bus_rm_device(i2cDevice);
    i2cDevice = NULL;i2cAddress = -1;
}

/**
 * @brief      Have the bus, and this device on it.
 */
static bool _OpenI2C(uint8_t device) {
    if (!isI2CReady) {
        _ForgetDevice();
        if (i2c != NULL) i2c_del_master_bus(i2c);
        i2c = NULL;
        esp_log_level_set("i2c.master",ESP_LOG_NONE);                               // Looking for devices that aren't there is usual.
        const i2c_master_bus_config_t config = { .clk_source = I2C_CLK_SRC_DEFAULT,.i2c_port = I2C_BUS,.sda_io_num = PIN_SDA,.scl_io_num = PIN_SCL,
                                                 .glitch_ignore_cnt = 7 };
        if (i2c_new_master_bus(&config,&i2c) != ESP_OK) { i2c = NULL;return false; }
        isI2CReady = true;
    }
    if (device > 0x7F) return false;
    if (device == i2cAddress) return true;
    _ForgetDevice();
    const i2c_device_config_t config = { .dev_addr_length = I2C_ADDR_BIT_LEN_7,.device_address = device,.scl_speed_hz = I2C_HZ };
    if (i2c_master_bus_add_device(i2c,&config,&i2cDevice) != ESP_OK) { i2cDevice = NULL;return false; }
    i2cAddress = device;
    return true;
}

static int _Timeout(int size) { return 50 + size / 5; }                             // Milliseconds : twice what it should take, and more

bool PINReadI2C(uint8_t device,uint8_t *data,int size) {
    if (!_OpenI2C(device)) return false;
    return ((size == 0) ? i2c_master_probe(i2c,device,50) : i2c_master_receive(i2cDevice,data,size,_Timeout(size))) == ESP_OK;
}

bool PINWriteI2C(uint8_t device,const uint8_t *data,int size) {
    if (!_OpenI2C(device)) return false;
    return ((size == 0) ? i2c_master_probe(i2c,device,50) : i2c_master_transmit(i2cDevice,data,size,_Timeout(size))) == ESP_OK;
}

// *******************************************************************************************
//
//                                  SPI, and the serial port
//
// *******************************************************************************************

static bool _OpenSPI(void) {
    if (isSPIReady) return true;
    if (spi != NULL) { spi_bus_remove_device(spi);spi_bus_free(SPI2_HOST);spi = NULL; }
    const spi_bus_config_t bus = { .miso_io_num = PIN_IN,.mosi_io_num = PIN_OUT,.sclk_io_num = PIN_CLOCK,.quadwp_io_num = -1,.quadhd_io_num = -1 };
    const spi_device_interface_config_t device = { .clock_speed_hz = SPI_HZ,.mode = 0,.spics_io_num = -1,.queue_size = 1 };
    if (spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_DISABLED) != ESP_OK) return false;
    if (spi_bus_add_device(SPI2_HOST,&device,&spi) != ESP_OK) { spi_bus_free(SPI2_HOST);spi = NULL;return false; }
    gpio_reset_pin(PIN_SELECT);gpio_set_level(PIN_SELECT,1);gpio_set_direction(PIN_SELECT,GPIO_MODE_OUTPUT);
    return isSPIReady = true;
}

/**
 * @brief      Send or receive, with the other end selected throughout.
 */
static bool _TransferSPI(uint8_t *in,const uint8_t *out,int size) {
    if (!_OpenSPI()) return false;
    uint8_t buffer[SPI_MOST] __attribute__((aligned(4)));
    bool ok = true;
    gpio_set_level(PIN_SELECT,0);
    for (int done = 0;done < size && ok;) {
        const int n = (size - done < SPI_MOST) ? size - done : SPI_MOST;
        if (out != NULL) memcpy(buffer,out + done,n); else memset(buffer,0,sizeof(buffer));
        spi_transaction_t t = { .length = n * 8,.tx_buffer = buffer,.rx_buffer = (in != NULL) ? buffer : NULL };
        ok = spi_device_polling_transmit(spi,&t) == ESP_OK;
        if (in != NULL) memcpy(in + done,buffer,n);
        done += n;
    }
    gpio_set_level(PIN_SELECT,1);
    return ok;
}

bool PINReadSPI(uint8_t *data,int size) { return _TransferSPI(data,NULL,size); }
bool PINWriteSPI(const uint8_t *data,int size) { return _TransferSPI(NULL,data,size); }

void PINSetSerial(int baud) {
    COMUartSetup(baud,8,0);
    if (!isSerialReady) uart_set_pin(UART_NUM_0,PIN_TX,PIN_RX,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE);
    isSerialReady = true;
}

#endif
