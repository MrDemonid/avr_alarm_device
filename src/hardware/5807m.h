#pragma once


#define I2C_SEQ  0x20       // I2C-Address RDA Chip for sequential  Access
#define I2C_INDX  0x22      // I2C-Address RDA Chip for Index  Access


// ----- Callback function types -----

/// callback function for passing RDS data.
typedef void (*receiveRDSFunction)(const uint16_t *block);


// ----- type definitions -----

/// Band datatype.
/// The BANDs a receiver probably can implement.
typedef enum
{
  RADIO_BAND_NONE    = 0, ///< No band selected.
  RADIO_BAND_FM      = 1, ///< FM band 87.5 - 108 MHz (USA, Europe) selected.
  RADIO_BAND_FMWORLD = 2, ///< FM band 76 - 108 MHz (Japan, Worldwide) selected.
  RADIO_BAND_FMJAPAN = 3, ///< FM band 76 - 91 MHz (Japan) selected.
  RADIO_BAND_FMEAST1 = 4, ///< FM band 65 - 76 MHz (East Europe) selected.
  RADIO_BAND_FMEAST2 = 5, ///< FM band 50 - 65 MHz (East Europe) selected.
  RADIO_BAND_MAX     = 5  ///< Maximal band enumeration value.
} RADIO_BAND;


// Frequency data type.
// Only 16 bits are used for any frequency value (not the real one)
typedef uint16_t RADIO_FREQ;


/// A structure that contains information about the radio features from the chip.
typedef struct
{
  bool active;   ///< receiving is active.
  uint8_t rssi;  ///< Radio Station Strength Information.
  bool rds;      ///< RDS information is available.
  bool tuned;    ///< A stable frequency is tuned.
  bool mono;     ///< Mono mode is on.
  bool stereo;   ///< Stereo audio is available
} RADIO_INFO;


/// a structure that contains information about the audio features
typedef struct
{
  uint8_t volume;
  bool mute;
  bool softmute;
  bool bassBoost;
} AUDIO_INFO;

// ----- common RADIO class definition -----


bool   rad_init(void);                    // initialize library and the chip.
void   rad_poweroff(void);                // switch the power off
void   rad_poweron(void);                 // switch the power on

// ----- Audio features -----
void    rad_setVolume(uint8_t newVolume); // Set the output volume of the chip to 0 .. 15.
uint8_t rad_getVolume(void);              // Retrieve the current output volume.

void   rad_setBassBoost(bool switchOn);   // Set the bass boost function on or off.
bool   rad_getBassBoost(void);            // Retrieve the current bass boost function setting.

void   rad_setMono(bool switchOn);        // Set the mono mode on or off.
bool   rad_getMono(void);                 // Retrieve the current mono mode setting.

void   rad_setMute(bool switchOn);        // Set the mute mode on or off.
bool   rad_getMute(void);                 // Retrieve the current mute mode setting.

void   rad_setSoftMute(bool switchOn);    // Set the soft mute mode (mute on low signals) on or off.
bool   rad_getSoftMute(void);             // Retrieve the current soft mute mode (mute on low signals) setting.

// ----- Receiver features -----

void rad_setBand(RADIO_BAND newBand);     // Set the current band.
RADIO_BAND rad_getBand(void);             // Retrieve the current band settings from the chip.

void rad_setFrequency(RADIO_FREQ newF);   // Set the frequency to be tuned.
RADIO_FREQ rad_getFrequency(void);        // Retrieve the current tuned frequency from the chip.

void rad_getRadioInfo(RADIO_INFO *info);
void rad_getAudioInfo(AUDIO_INFO *info) ;

RADIO_FREQ rad_getMinFrequency(void);
RADIO_FREQ rad_getMaxFrequency(void);
RADIO_FREQ rad_getFrequencyStep(void);

void rad_formatFrequency(char *s);        // return frequency in string format

/*
  ----- seek features -----
*/
void rad_seekUp(bool toNextSender);       // start seek mode upwards
void rad_seekDown(bool toNextSender);     // start seek mode downwards
