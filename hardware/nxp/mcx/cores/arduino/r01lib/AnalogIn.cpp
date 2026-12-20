/**
 * @file    AnalogIn.cpp
 * @brief   Mbed-compatible AnalogIn implementation for r01lib (FRDM-MCXA153)
 *
 * Verified against the FRDM-MCXA153 SDK LPADC polling example
 * (examples/driver_examples/lpadc/polling) before writing this file:
 *  - referenceVoltageSource for VDDA on this board is
 *    `kLPADC_ReferenceVoltageAlt3` (not Alt1 — Alt1/Alt2/Alt3 are just
 *    numbered options; which one is VDDA is board-wiring dependent).
 *  - powerLevelMode: Alt1 is the *lowest* power/precision setting and
 *    Alt4 the highest (SDK doc order runs low->high), so Alt4 is used here.
 *  - `LPADC_DoAutoCalibration()` is required on this part, gated by
 *    FSL_FEATURE_LPADC_HAS_CTRL_CAL_REQ (both this feature and
 *    ...CTRL_CALOFS happen to be 1 on MCXA153, but CAL_REQ is the one the
 *    NXP example actually gates the calibration call with).
 *  - FSL_FEATURE_LPADC_FIFO_COUNT is 1 on this part, so `LPADC_GetConvResult()`
 *    takes no FIFO-index argument and FIFO reset is `LPADC_DoResetFIFO()`
 *    (no "0" suffix) — the 2-FIFO variants of these calls don't exist here.
 *
 * @copyright Copyright (c) 2026 Tedd OKANO
 * SPDX-License-Identifier: MIT
 */

#if defined( CPU_MCXA153VLH ) || defined( CPU_MCXA156VLL )

extern "C" {
#include "fsl_reset.h"
}

#include "AnalogIn.h"
#include "mcu.h"
#include "pin_registry.h"

/*
 *  FRDM-MCXA156 works the same way, on its second LPADC: all six of its
 *  analog pins are ADC1 inputs (Zephyr's MCXA156VLL-pinctrl.h), and the
 *  SDK's FRDM-MCXA156 LPADC polling example uses ADC1 with the same VDDA
 *  reference (kLPADC_ReferenceVoltageAlt3) and FRO12M clock as here.
 */
#if defined( CPU_MCXA153VLH )
    #define ANALOGIN_ADC        ADC0
    #define ANALOGIN_ADC_GATE   kCLOCK_GateADC0
    #define ANALOGIN_ADC_RST    kADC0_RST_SHIFT_RSTn
    #define ANALOGIN_ADC_DIV    kCLOCK_DivADC0
    #define ANALOGIN_ADC_CLK    kFRO12M_to_ADC0
#elif defined( CPU_MCXA156VLL )
    #define ANALOGIN_ADC        ADC1
    #define ANALOGIN_ADC_GATE   kCLOCK_GateADC1
    #define ANALOGIN_ADC_RST    kADC1_RST_SHIFT_RSTn
    #define ANALOGIN_ADC_DIV    kCLOCK_DivADC1
    #define ANALOGIN_ADC_CLK    kFRO12M_to_ADC1
#endif

uint8_t AnalogIn::_instance_count = 0;
bool    AnalogIn::_calibrated     = false;

namespace {

struct AnalogPinDescriptor {
    int         pin;             // io.h logical pin (A0..A3, A0..A5 on A156)
    PORT_Type  *port;
    uint32_t    port_pin;
    uint32_t    input_positive;  // hardware ADCn_An number
};

#if defined( CPU_MCXA153VLH )
const AnalogPinDescriptor s_pins[] = {
    //  pin  port   pin#  ADC0_An
    { A0,  PORT1, 10u,  8u },
    { A1,  PORT1, 12u, 10u },
    { A2,  PORT1, 13u, 11u },
    { A3,  PORT2,  0u,  0u },
};
#elif defined( CPU_MCXA156VLL )
const AnalogPinDescriptor s_pins[] = {
    //  pin  port   pin#  ADC1_An
    { A0,  PORT1, 10u,  8u },
    { A1,  PORT2,  5u,  1u },
    { A2,  PORT2,  3u,  4u },
    { A3,  PORT2,  4u,  0u },
    { A4,  PORT1, 12u, 10u },
    { A5,  PORT1, 13u, 11u },
};
#endif

} // namespace

void AnalogIn::resolve_pin( int pin )
{
    for ( size_t i = 0; i < sizeof( s_pins ) / sizeof( s_pins[0] ); i++ )
    {
        if ( s_pins[ i ].pin == pin )
        {
            _input_positive = (uint8_t)s_pins[ i ].input_positive;
            _channel_id     = (uint8_t)( i + 1 );   // dedicated LPADC CMD1..CMD4 (CMD1..CMD6 on A156)
            _pin            = pin;

            port_pin_config_t cfg = {
                kPORT_PullDisable,
                kPORT_LowPullResistor,
                kPORT_FastSlewRate,
                kPORT_PassiveFilterDisable,
                kPORT_OpenDrainDisable,
                kPORT_LowDriveStrength,
                kPORT_NormalDriveStrength,
                kPORT_MuxAlt0,               // ADCn_An
                kPORT_InputBufferDisable,    // required for analog function
                kPORT_InputNormal,
                kPORT_UnlockRegister
            };
            PORT_SetPinConfig( s_pins[ i ].port, s_pins[ i ].port_pin, &cfg );
            return;
        }
    }

    _input_positive = 0;
    _channel_id      = 0;
    _pin             = -1;
}

void AnalogIn::_acquire_peripheral( void )
{
    if ( _instance_count == 0 )
    {
        CLOCK_EnableClock( ANALOGIN_ADC_GATE );
        RESET_ReleasePeripheralReset( ANALOGIN_ADC_RST );

        // ADCK (conversion clock) source — without this, LPADC_Init()
        // succeeds but no conversion/calibration cycle ever completes and
        // LPADC_DoAutoCalibration() spins forever polling GCC[0].RDY.
        CLOCK_SetClockDiv( ANALOGIN_ADC_DIV, 1u );
        CLOCK_AttachClk( ANALOGIN_ADC_CLK );

        lpadc_config_t cfg;
        LPADC_GetDefaultConfig( &cfg );
        cfg.enableAnalogPreliminary = true;
        cfg.referenceVoltageSource  = kLPADC_ReferenceVoltageAlt3;   // VDDA
        cfg.powerLevelMode          = kLPADC_PowerLevelAlt4;         // highest accuracy
        LPADC_Init( ANALOGIN_ADC, &cfg );

#if defined( FSL_FEATURE_LPADC_HAS_CTRL_CAL_REQ ) && FSL_FEATURE_LPADC_HAS_CTRL_CAL_REQ
        if ( !_calibrated )
        {
            LPADC_DoAutoCalibration( ANALOGIN_ADC );
            _calibrated = true;
        }
#endif
    }

    _instance_count++;
}

void AnalogIn::_release_peripheral( void )
{
    _instance_count--;

    if ( _instance_count == 0 )
    {
        LPADC_Deinit( ANALOGIN_ADC );
        _calibrated = false;   // re-calibrate on the next acquire after a full deinit
    }
}

AnalogIn::AnalogIn( int pin )
    : Obj( true ), _channel_id( 0 ), _input_positive( 0 ), _pin( -1 )
{
    resolve_pin( pin );

    if ( -1 == _pin )
    {
        panic( "AnalogIn: unsupported analog pin" );
        return;
    }

    _acquire_peripheral();

    lpadc_conv_command_config_t cmd;
    LPADC_GetDefaultConvCommandConfig( &cmd );
    cmd.channelNumber            = _input_positive;
    cmd.conversionResolutionMode = kLPADC_ConversionResolutionStandard;  // 12-bit
    LPADC_SetConvCommandConfig( ANALOGIN_ADC, _channel_id, &cmd );

    uint8_t pin8 = (uint8_t)_pin;
    pin_registry_note( this, "AnalogIn", &pin8, 1, (uint8_t)kPORT_MuxAlt0 );
}

AnalogIn::~AnalogIn()
{
    pin_registry_forget( this );

    if ( -1 == _pin )
        return;

    _release_peripheral();
}

uint16_t AnalogIn::sample_raw( void )
{
    if ( -1 == _pin )
        return 0;

    lpadc_conv_trigger_config_t trig;
    LPADC_GetDefaultConvTriggerConfig( &trig );
    trig.targetCommandId       = _channel_id;
    trig.enableHardwareTrigger = false;
    LPADC_SetConvTriggerConfig( ANALOGIN_ADC, 0u, &trig );

    LPADC_DoResetFIFO( ANALOGIN_ADC );
    LPADC_DoSoftwareTrigger( ANALOGIN_ADC, 1u );   // trigger0 mask

    lpadc_conv_result_t result;
    while ( !LPADC_GetConvResult( ANALOGIN_ADC, &result ) )
        ;

    return (uint16_t)( ( result.convValue >> 3u ) & 0x0FFFu );
}

uint16_t AnalogIn::read_u16( void )
{
    return (uint16_t)( sample_raw() << 4u );
}

float AnalogIn::read( void )
{
    return (float)read_u16() / 65535.0f;
}

AnalogIn::operator float()
{
    return read();
}

#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )

#include "AnalogIn.h"
#include "mcu.h"
#include "pin_registry.h"

uint8_t AnalogIn::_instance_count = 0;
bool    AnalogIn::_calibrated     = false;

namespace {

struct AnalogPinDescriptor {
    int                          pin;             // io.h logical pin (A2..A5)
    PORT_Type                   *port;
    uint32_t                     port_pin;
    uint32_t                     channel_number;   // hardware ADC0 channel (shared A/B pair)
    lpadc_sample_channel_mode_t  side;
};

#if defined( CPU_MCXN947VDF )
const AnalogPinDescriptor s_pins[] = {
    //  pin  port    pin#  channel  side
    { A2,  PORT0, 14u, 14u, kLPADC_SampleChannelSingleEndSideB },
    { A3,  PORT0, 22u, 14u, kLPADC_SampleChannelSingleEndSideA },
    { A4,  PORT0, 15u, 15u, kLPADC_SampleChannelSingleEndSideB },
    { A5,  PORT0, 23u, 15u, kLPADC_SampleChannelSingleEndSideA },
};
#elif defined( CPU_MCXN236VDF )
// ADC0 inputs per Zephyr's MCXN236VDF-pinctrl.h. A1/A2 read correctly only
// with R25/R67 removed (PIN_MAPPING_N236.md).
const AnalogPinDescriptor s_pins[] = {
    //  pin  port    pin#  channel  side
    { A0,  PORT4,  6u,  3u, kLPADC_SampleChannelSingleEndSideA },
    { A1,  PORT4, 15u,  1u, kLPADC_SampleChannelSingleEndSideA },
    { A2,  PORT4, 16u,  6u, kLPADC_SampleChannelSingleEndSideA },
    { A4,  PORT4, 12u,  5u, kLPADC_SampleChannelSingleEndSideA },
    { A5,  PORT4, 13u,  5u, kLPADC_SampleChannelSingleEndSideB },
};
#endif

} // namespace

void AnalogIn::resolve_pin( int pin )
{
    for ( size_t i = 0; i < sizeof( s_pins ) / sizeof( s_pins[0] ); i++ )
    {
        if ( s_pins[ i ].pin == pin )
        {
            _channel_number = (uint8_t)s_pins[ i ].channel_number;
            _side           = s_pins[ i ].side;
            _channel_id     = (uint8_t)( i + 1 );   // dedicated LPADC CMD1..CMD4
            _pin            = pin;

            // Named-field init, not positional: port_pin_config_t is a
            // bitfield struct whose field set depends on which
            // FSL_FEATURE_PORT_HAS_* macros this chip defines (N947 has no
            // driveStrength1 field, unlike some other MCX parts), so
            // positional aggregate init is fragile across chips.
            port_pin_config_t cfg = {};
            cfg.pullSelect          = kPORT_PullDisable;
            cfg.slewRate            = kPORT_FastSlewRate;
            cfg.passiveFilterEnable = kPORT_PassiveFilterDisable;
            cfg.openDrainEnable     = kPORT_OpenDrainDisable;
            cfg.driveStrength       = kPORT_LowDriveStrength;
            cfg.mux                 = kPORT_MuxAlt0;   // ADC0_Bxx/ADC0_Axx
            cfg.inputBuffer         = kPORT_InputBufferDisable;  // required for analog function
            cfg.lockRegister        = kPORT_UnlockRegister;
            PORT_SetPinConfig( s_pins[ i ].port, s_pins[ i ].port_pin, &cfg );
            return;
        }
    }

    _channel_number = 0;
    _channel_id     = 0;
    _pin            = -1;
}

void AnalogIn::_acquire_peripheral( void )
{
    if ( _instance_count == 0 )
    {
        CLOCK_EnableClock( kCLOCK_Adc0 );
        RESET_ReleasePeripheralReset( kADC0_RST_SHIFT_RSTn );

        // ADCK (conversion clock) source -- same requirement as A153: without
        // this LPADC_Init() succeeds but no conversion/calibration cycle ever
        // completes.
        CLOCK_SetClkDiv( kCLOCK_DivAdc0Clk, 1u );
        CLOCK_AttachClk( kFRO_HF_to_ADC0 );

        // N947-specific: the VREF block supplies LPADC's bias current on this
        // chip (A153 didn't need this) -- must be enabled/initialized before
        // LPADC_Init(), per NXP's own FRDM-MCXN947 LPADC polling example.
        SPC_EnableActiveModeAnalogModules( SPC0, kSPC_controlVref );

        vref_config_t vref_cfg;
        VREF_GetDefaultConfig( &vref_cfg );
        vref_cfg.bufferMode = kVREF_ModeBandgapOnly;
        VREF_Init( VREF0, &vref_cfg );

        lpadc_config_t cfg;
        LPADC_GetDefaultConfig( &cfg );
        cfg.enableAnalogPreliminary = true;
        cfg.referenceVoltageSource  = kLPADC_ReferenceVoltageAlt3;   // VDDA
        LPADC_Init( ADC0, &cfg );

#if defined( FSL_FEATURE_LPADC_HAS_CTRL_CAL_REQ ) && FSL_FEATURE_LPADC_HAS_CTRL_CAL_REQ
        if ( !_calibrated )
        {
            LPADC_DoAutoCalibration( ADC0 );
            _calibrated = true;
        }
#endif
    }

    _instance_count++;
}

void AnalogIn::_release_peripheral( void )
{
    _instance_count--;

    if ( _instance_count == 0 )
    {
        LPADC_Deinit( ADC0 );
        _calibrated = false;   // re-calibrate on the next acquire after a full deinit
    }
}

AnalogIn::AnalogIn( int pin )
    : Obj( true ), _channel_id( 0 ), _channel_number( 0 ), _side( kLPADC_SampleChannelSingleEndSideA ), _pin( -1 )
{
    resolve_pin( pin );

    if ( -1 == _pin )
    {
        panic( "AnalogIn: unsupported analog pin" );
        return;
    }

    _acquire_peripheral();

    lpadc_conv_command_config_t cmd;
    LPADC_GetDefaultConvCommandConfig( &cmd );
    cmd.channelNumber            = _channel_number;
    cmd.sampleChannelMode        = _side;
    cmd.conversionResolutionMode = kLPADC_ConversionResolutionStandard;  // 12-bit
    LPADC_SetConvCommandConfig( ADC0, _channel_id, &cmd );

    uint8_t pin8 = (uint8_t)_pin;
    pin_registry_note( this, "AnalogIn", &pin8, 1, (uint8_t)kPORT_MuxAlt0 );
}

AnalogIn::~AnalogIn()
{
    pin_registry_forget( this );

    if ( -1 == _pin )
        return;

    _release_peripheral();
}

uint16_t AnalogIn::sample_raw( void )
{
    if ( -1 == _pin )
        return 0;

    lpadc_conv_trigger_config_t trig;
    LPADC_GetDefaultConvTriggerConfig( &trig );
    trig.targetCommandId       = _channel_id;
    trig.enableHardwareTrigger = false;
    LPADC_SetConvTriggerConfig( ADC0, 0u, &trig );

    LPADC_DoResetFIFO0( ADC0 );
    LPADC_DoSoftwareTrigger( ADC0, 1u );   // trigger0 mask

    lpadc_conv_result_t result;
    while ( !LPADC_GetConvResult( ADC0, &result, 0u ) )
        ;

    return (uint16_t)( ( result.convValue >> 3u ) & 0x0FFFu );
}

uint16_t AnalogIn::read_u16( void )
{
    return (uint16_t)( sample_raw() << 4u );
}

float AnalogIn::read( void )
{
    return (float)read_u16() / 65535.0f;
}

AnalogIn::operator float()
{
    return read();
}

#elif defined( CPU_MCXC444VLH )

#include "AnalogIn.h"
#include "mcu.h"
#include "pin_registry.h"

namespace {

struct analog_pin
{
    int         pin;
    PORT_Type   *port;
    uint32_t    port_pin;
    uint8_t     channel;    // ADC0_SEn
};

const analog_pin s_pins[] = {
    { A0, PORTB, 0u,  8u  },
    { A1, PORTB, 1u,  9u  },
    { A2, PORTB, 2u,  12u },
    { A3, PORTB, 3u,  13u },
    { A4, PORTC, 2u,  11u },
    { A5, PORTC, 1u,  15u },
};

} // namespace

uint8_t AnalogIn::_instance_count = 0;

void AnalogIn::_acquire_peripheral( void )
{
    if ( _instance_count == 0 )
    {
        adc16_config_t cfg;
        ADC16_GetDefaultConfig( &cfg );
        cfg.resolution = kADC16_ResolutionSE16Bit;

        // The board leaves the VREFH pin open (JP6), so the alternate
        // reference, VALTH/VALTL (VDDA/VSSA): the board's board.h sets
        // BOARD_ADC_USE_ALT_VREF, and the SDK's ADC16 demos use it. With
        // VREFH every input, the bandgap included, read full scale
        cfg.referenceVoltageSource = kADC16_ReferenceVoltageSourceValt;

        // The default, the asynchronous clock divided by 8, is 0.38-0.91MHz,
        // below the data sheet's 2.0MHz floor for 16-bit conversions. The
        // 24MHz bus clock divided by 8 is 3MHz: inside 2.0-12.0MHz, and at
        // most the 4MHz the reference manual asks for while calibrating
        cfg.clockSource     = kADC16_ClockSourceAlt0;   // bus clock
        cfg.clockDivider    = kADC16_ClockDivider8;
        ADC16_Init( ADC0, &cfg );           // also turns the ADC0 clock on
        ADC16_EnableHardwareTrigger( ADC0, false );

        // Calibrate with the most averaging, as the reference manual
        // advises, then keep a little for the readings themselves
        ADC16_SetHardwareAverage( ADC0, kADC16_HardwareAverageCount32 );
        (void)ADC16_DoAutoCalibration( ADC0 );
        ADC16_SetHardwareAverage( ADC0, kADC16_HardwareAverageCount4 );
    }

    _instance_count++;
}

void AnalogIn::_release_peripheral( void )
{
    _instance_count--;

    if ( _instance_count == 0 )
        ADC16_Deinit( ADC0 );
}

AnalogIn::AnalogIn( int pin )
    : Obj( true ), _channel( 0 ), _pin( -1 )
{
    for ( size_t i = 0; i < sizeof( s_pins ) / sizeof( s_pins[0] ); i++ )
    {
        if ( s_pins[ i ].pin == pin )
        {
            _channel    = s_pins[ i ].channel;
            _pin        = pin;

            // ALT0: the analog function, which also turns the digital input off
            PORT_SetPinMux( s_pins[ i ].port, s_pins[ i ].port_pin, kPORT_PinDisabledOrAnalog );
            break;
        }
    }

    if ( -1 == _pin )
    {
        panic( "AnalogIn: unsupported analog pin" );
        return;
    }

    _acquire_peripheral();

    uint8_t pin8 = (uint8_t)_pin;
    pin_registry_note( this, "AnalogIn", &pin8, 1, (uint8_t)kPORT_PinDisabledOrAnalog );
}

AnalogIn::~AnalogIn()
{
    pin_registry_forget( this );

    if ( -1 == _pin )
        return;

    _release_peripheral();
}

uint16_t AnalogIn::read_u16( void )
{
    if ( -1 == _pin )
        return 0;

    adc16_channel_config_t ch;
    ch.channelNumber                        = _channel;
    ch.enableInterruptOnConversionCompleted = false;
#if defined( FSL_FEATURE_ADC16_HAS_DIFF_MODE ) && FSL_FEATURE_ADC16_HAS_DIFF_MODE
    ch.enableDifferentialConversion         = false;
#endif
    ADC16_SetChannelConfig( ADC0, 0u, &ch );    // starts the conversion

    while ( 0u == ( kADC16_ChannelConversionDoneFlag & ADC16_GetChannelStatusFlags( ADC0, 0u ) ) )
        ;

    return (uint16_t)ADC16_GetChannelConversionValue( ADC0, 0u );
}

float AnalogIn::read( void )
{
    return (float)read_u16() / 65535.0f;
}

AnalogIn::operator float()
{
    return read();
}

#else
#error "AnalogIn.cpp: no analog inputs for this chip"
#endif
