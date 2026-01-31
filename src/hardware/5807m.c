#include "../config.h"
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/sleep.h>
#include <stdbool.h>
#include <string.h>

#include "i2c.h"
#include "5807m.h"
#include "../lstdio.h"



#define RADIO_REG_CHIPID            0x00

#define RADIO_REG_CTRL              0x02
#define RADIO_REG_CTRL_OUTPUT       0x8000
#define RADIO_REG_CTRL_UNMUTE       0x4000
#define RADIO_REG_CTRL_MONO         0x2000
#define RADIO_REG_CTRL_BASS         0x1000
#define RADIO_REG_CTRL_SEEKUP       0x0200
#define RADIO_REG_CTRL_SEEK         0x0100
#define RADIO_REG_CTRL_RDS          0x0008
#define RADIO_REG_CTRL_NEW          0x0004
#define RADIO_REG_CTRL_RESET        0x0002
#define RADIO_REG_CTRL_ENABLE       0x0001

#define RADIO_REG_CHAN              0x03
#define RADIO_REG_CHAN_SPACE        0x0003
#define RADIO_REG_CHAN_SPACE_100    0x0000
#define RADIO_REG_CHAN_SPACE_50     0x0002
#define RADIO_REG_CHAN_BAND         0x000C
#define RADIO_REG_CHAN_BAND_FM      0x0000
#define RADIO_REG_CHAN_BAND_FMWORLD 0x0008
#define RADIO_REG_CHAN_TUNE         0x0010
#define RADIO_REG_CHAN_NR           0x7FC0

#define RADIO_REG_R4                0x04
#define RADIO_REG_R4_EM50           0x0800
#define RADIO_REG_R4_SOFTMUTE       0x0200
#define RADIO_REG_R4_AFC            0x0100

#define RADIO_REG_VOL               0x05
#define RADIO_REG_VOL_VOL           0x000F

#define RADIO_REG_RA                0x0A
#define RADIO_REG_RA_RDS            0x8000
#define RADIO_REG_RA_RDSBLOCK       0x0800
#define RADIO_REG_RA_STEREO         0x0400
#define RADIO_REG_RA_NR             0x03FF

#define RADIO_REG_RB                0x0B
#define RADIO_REG_RB_FMTRUE         0x0100
#define RADIO_REG_RB_FMREADY        0x0080

#define RADIO_REG_RDS0              0x0C
#define RADIO_REG_RDSA              0x0C
#define RADIO_REG_RDSB              0x0D
#define RADIO_REG_RDSC              0x0E
#define RADIO_REG_RDSD              0x0F


static uint8_t _volume;    ///< Last set volume level.
static bool    _bassBoost; ///< Last set bass Boost effect.
static bool    _mono;      ///< Last set mono effect.
static bool    _mute;      ///< Last set mute effect.
static bool    _softMute;  ///< Last set softMute effect.

static RADIO_BAND _band;   ///< Last set band.

static RADIO_FREQ _freqLow;    ///< Lowest frequency of the current selected band.
static RADIO_FREQ _freqHigh;   ///< Highest frequency of the current selected band.
static RADIO_FREQ _freqSteps;  ///< Resulution of the tuner.

uint16_t registers[16];  // memory representation of the registers


// ----- low level communication to the chip using I2C bus
void rad_write16(uint16_t val);
uint16_t rad_read16(void);
uint16_t rad_eread16(void);
void rad_saveRegisters();
void rad_saveRegister(uint8_t regNr);
void rad_readRegisters(void);


/*
  initialize all internals.
*/
bool rad_init()
{
    bool result = false;                // no chip found yet.

    memset(registers, 0, sizeof(registers));
    _volume = 0;
    _bassBoost = 0;
    _mono = 0;
    _mute = 0;
    _softMute = 0;

    _band = 0;

    _freqLow = 0;
    _freqHigh = 0;
    _freqSteps = 0;

    i2c_init();
    if (i2c_start())
    {
        result = i2c_sendAddress(I2C_INDX | I2C_WRITE);
        i2c_stop();
    }
    if (result)
    {
        // initialize all registers
        registers[RADIO_REG_CHIPID] = 0x5800;  // 00 id
        registers[1] = 0x0000;                 // 01 not used
        registers[RADIO_REG_CTRL] = (RADIO_REG_CTRL_RESET | RADIO_REG_CTRL_ENABLE);
        rad_setBand(RADIO_BAND_FM);
        registers[RADIO_REG_R4] = RADIO_REG_R4_EM50;
        registers[RADIO_REG_VOL] = 0x9081;
        registers[6] = 0x0000;
        registers[7] = 0x0000;
        registers[8] = 0x0000;
        registers[9] = 0x0000;
        // reset the chip
        rad_saveRegisters();

        registers[RADIO_REG_CTRL] = RADIO_REG_CTRL_ENABLE;
        rad_saveRegister(RADIO_REG_CTRL);
    }
  return result;
}

/*
  switch the power off
*/
void rad_poweroff(void)
{
    rad_setVolume(0);
    rad_setMute(true);
    registers[RADIO_REG_CTRL] &= 0x7FFE;// power:off, line out:high impedance
    rad_saveRegisters();
}

/*
  switch the power on
*/
void rad_poweron(void)
{
    registers[RADIO_REG_CTRL] |= 0x8001;// power:on,line out: normal
    rad_saveRegisters();
}


/*
  ----- Volume control -----
*/
void rad_setVolume(uint8_t newVolume)
{
    _volume = newVolume;
    newVolume &= RADIO_REG_VOL_VOL;
    registers[RADIO_REG_VOL] &= (~RADIO_REG_VOL_VOL);
    registers[RADIO_REG_VOL] |= newVolume;
    rad_saveRegister(RADIO_REG_VOL);
}

uint8_t rad_getVolume(void)
{
    return(_volume);
}


/*
  ----- bass boost control -----
*/

void rad_setBassBoost(bool switchOn)
{
    uint16_t regCtrl;

    _bassBoost = switchOn;
    regCtrl = registers[RADIO_REG_CTRL];
    if (switchOn)
    {
        regCtrl |= RADIO_REG_CTRL_BASS;
    } else
    {
        regCtrl &= (~RADIO_REG_CTRL_BASS);
    }
    registers[RADIO_REG_CTRL] = regCtrl;
    rad_saveRegister(RADIO_REG_CTRL);
}


bool rad_getBassBoost(void)
{
    return _bassBoost;
}


// ----- mono control -----

void rad_setMono(bool switchOn)
{
    _mono = switchOn;
    registers[RADIO_REG_CTRL] &= (~RADIO_REG_CTRL_SEEK);
    if (switchOn)
    {
        registers[RADIO_REG_CTRL] |= RADIO_REG_CTRL_MONO;
    } else {
        registers[RADIO_REG_CTRL] &= ~RADIO_REG_CTRL_MONO;
    }
    rad_saveRegister(RADIO_REG_CTRL);
}


bool rad_getMono(void)
{
    return(_mono);
}


/*
  ----- mute control -----
*/
void rad_setMute(bool switchOn)
{
    _mute = switchOn;

    if (switchOn)
    {
        registers[RADIO_REG_CTRL] &= (~RADIO_REG_CTRL_UNMUTE);
    } else {
        registers[RADIO_REG_CTRL] |= RADIO_REG_CTRL_UNMUTE;
    }
    rad_saveRegister(RADIO_REG_CTRL);
}


bool rad_getMute(void)
{
    return _mute;
}


/*
  ----- softmute control -----
*/
void rad_setSoftMute(bool switchOn)
{
    _softMute = switchOn;

    if (switchOn)
    {
        registers[RADIO_REG_R4] |= (RADIO_REG_R4_SOFTMUTE);
    } else {
        registers[RADIO_REG_R4] &= (~RADIO_REG_R4_SOFTMUTE);
    }
    rad_saveRegister(RADIO_REG_R4);
}


bool rad_getSoftMute(void)
{
    return _softMute;
}



/*
  ----- receiver control -----
*/

// some implementations to return internal variables if used by concrete chip implementations
void rad_setBand(RADIO_BAND newBand)
{
    uint16_t r;

    _freqLow = 8700;
    _freqHigh = 10800;
    _freqSteps = 5;
    r = RADIO_REG_CHAN_BAND_FM;
    _band = RADIO_BAND_FM;
    if (newBand == RADIO_BAND_FMWORLD)
    {
        _freqLow = 7600;
        //_freqHigh = 10800;
        r = RADIO_REG_CHAN_BAND_FMWORLD;
        _band = RADIO_BAND_FMWORLD;
    }
    registers[RADIO_REG_CHAN] = (r | RADIO_REG_CHAN_SPACE_50); // set 50 kHz spacing
}

RADIO_BAND rad_getBand(void)
{
    return _band;
}


void rad_setFrequency(RADIO_FREQ newF)
{
    uint16_t newChannel;
    uint16_t regChannel = registers[RADIO_REG_CHAN] & (RADIO_REG_CHAN_SPACE | RADIO_REG_CHAN_BAND);

    if (newF < _freqLow)
        newF = _freqLow;
    if (newF > _freqHigh)
        newF = _freqHigh;
    newChannel = (newF - _freqLow) / 5;

    regChannel += RADIO_REG_CHAN_TUNE; // enable tuning
    regChannel |= newChannel << 6;

    // enable output and unmute
    registers[RADIO_REG_CTRL] |= RADIO_REG_CTRL_OUTPUT | RADIO_REG_CTRL_UNMUTE | RADIO_REG_CTRL_RDS | RADIO_REG_CTRL_ENABLE; //  | RADIO_REG_CTRL_NEW
    rad_saveRegister(RADIO_REG_CTRL);

    registers[RADIO_REG_CHAN] = regChannel;
    rad_saveRegister(RADIO_REG_CHAN);

    // adjust Volume
    rad_saveRegister(RADIO_REG_VOL);
}

// retrieve the real frequency from the chip after automatic tuning.
RADIO_FREQ rad_getFrequency(void)
{
    uint16_t ch;

    // check register A
    i2c_init();
    if (i2c_start())
    {
        if (i2c_sendAddress(I2C_SEQ | I2C_READ))
        {
            registers[RADIO_REG_RA] = rad_eread16();
        }
        i2c_stop();
    }
    ch = registers[RADIO_REG_RA] & RADIO_REG_RA_NR;
    return (_freqLow + (ch * 5)); // assume 50 kHz spacing
}  // getFrequency


RADIO_FREQ rad_getMinFrequency(void)
{
    return _freqLow;
}

RADIO_FREQ rad_getMaxFrequency(void)
{
    return _freqHigh;
}

RADIO_FREQ rad_getFrequencyStep(void)
{
    return _freqSteps;
}


void rad_getRadioInfo(RADIO_INFO *info)
{
    // set everything to false and 0.
    memset(info, 0, sizeof(RADIO_INFO));
    // read data from registers A .. F of the chip into class memory
    rad_readRegisters();
    info->active = true; // ???
    if (registers[RADIO_REG_RA] & RADIO_REG_RA_STEREO)
        info->stereo = true;
    if (registers[RADIO_REG_RA] & RADIO_REG_RA_RDS)
        info->rds = true;
    info->rssi = registers[RADIO_REG_RB] >> 10;
    if (registers[RADIO_REG_RB] & RADIO_REG_RB_FMTRUE)
        info->tuned = true;
    if (registers[RADIO_REG_CTRL] & RADIO_REG_CTRL_MONO)
        info->mono = true;
}


// Return current settings as far as no chip is required.
// When using the radio::setXXX methods, no chip specific implementation is needed.
void rad_getAudioInfo(AUDIO_INFO *info)
{
    // set everything to false and 0.
    memset(info, 0, sizeof(AUDIO_INFO));
    info->volume = _volume;
    info->mute = _mute;
    info->softmute = _softMute;
    info->bassBoost = _bassBoost;
}


// format the current frequency for display and printing
void rad_formatFrequency(char *s)
{
    RADIO_BAND b;
    RADIO_FREQ f, fint, rem;

    b = rad_getBand();
    f = rad_getFrequency();

    if (s != 0)
    {
        *s = '\0';

        if ((b == RADIO_BAND_FM) || (b == RADIO_BAND_FMWORLD))
        {
            fint = f / 100;
            rem = f - (fint * 100);
            lxsprintf(s, FSTR("%03u.%02u;<"), fint, rem);
        }
    }
}



/*
  ----- seek features -----
*/

// start seek mode upwards
void rad_seekUp(bool toNextSender)
{
    // start seek mode
    registers[RADIO_REG_CTRL] |= RADIO_REG_CTRL_SEEKUP;
    registers[RADIO_REG_CTRL] |= RADIO_REG_CTRL_SEEK;
    rad_saveRegister(RADIO_REG_CTRL);

    if (! toNextSender)
    {
        // stop scanning right now
        registers[RADIO_REG_CTRL] &= (~RADIO_REG_CTRL_SEEK);
        rad_saveRegister(RADIO_REG_CTRL);
    }
}

// start seek mode downwards
void rad_seekDown(bool toNextSender)
{
    registers[RADIO_REG_CTRL] &= (~RADIO_REG_CTRL_SEEKUP);
    registers[RADIO_REG_CTRL] |= RADIO_REG_CTRL_SEEK;
    rad_saveRegister(RADIO_REG_CTRL);

    if (! toNextSender)
    {
        // stop scanning right now
        registers[RADIO_REG_CTRL] &= (~RADIO_REG_CTRL_SEEK);
        rad_saveRegister(RADIO_REG_CTRL);
    }
}



void rad_write16(uint16_t val)
{
  i2c_sendByte(val >> 8);
  i2c_sendByte(val & 0xFF);
}


void rad_saveRegisters()
{
    uint8_t i;
    i2c_init();
    if (i2c_start())
    {
        if (i2c_sendAddress(I2C_SEQ | I2C_WRITE))
        {
            for (i = 2; i <= 6; i++)
                rad_write16(registers[i]);
        }
        i2c_stop();
    }
}


void rad_saveRegister(uint8_t regNr)
{
    i2c_init();
    if (i2c_start())
    {
        if (i2c_sendAddress(I2C_INDX | I2C_WRITE))
        {
            i2c_sendByte(regNr);
            rad_write16(registers[regNr]);
        }
        i2c_stop();
    }
}


uint16_t rad_eread16(void)
{
    uint8_t h, l;

    i2c_receiveByteACK(&h);
    i2c_receiveByteNACK(&l);
    return ((uint16_t) h << 8) | l;
}

uint16_t rad_read16(void)
{
    uint8_t h, l;
    i2c_receiveByteACK(&h);
    i2c_receiveByteACK(&l);
    return ((uint16_t) h << 8) | l;
}

// Load all status registers from to the chip
// registers 0A through 0F
// using the sequential read access mode.
void rad_readRegisters(void)
{
    uint8_t i;

    i2c_init();
    if (i2c_start())
    {
        if (i2c_sendAddress(I2C_SEQ | I2C_READ))
        {
            for (i = 0; i < 5; i++)
            {
                registers[0xA+i] = rad_read16();
            }
            registers[0xA+i] = rad_eread16();

        }
        i2c_stop();
    }
}
