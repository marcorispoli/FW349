#ifndef _EXPOSURE_H    
#define _EXPOSURE_H

#include "definitions.h"  
#include "application.h"  

#undef ext
#undef ext_static

#ifdef _EXPOSURE_C
    #define ext
    #define ext_static static 
#else
    #define ext extern
    #define ext_static extern
#endif



/*!
 * \defgroup  ExposureImplementation Exposure Implementation Details
 * \ingroup implementationGroup
 */

/*!
 * \defgroup  Exposure Exposure - Requirement Description
 * \ingroup descriptionGroup
 */

/*!
 * \defgroup  ExposureCanInterface Exposure Can Interface
 * \ingroup Exposure
 */

/*!
 * \defgroup  ExposureInternalInterface Exposure - Internal Interface Description
 * \ingroup Exposure
 */

/*!
 * \defgroup  ExposureInternalData Exposure - Internal Data Description
 * \ingroup Exposure
 */

/**
 * \addtogroup Exposure
 * 
 * \section ExposureSection Exposure Implementation Description
 * 
 * # Overview
 * 
 * 
 */

// Definizione delle unità di periodoper il timer TC4 usato per le esposizioni
#define TC4_TICK_us 21.333
#define TC4_PERIOD_ms(x) ((unsigned short) ((float) x * 1000 / TC4_TICK_us))

#define MANUAL_2D_CALLBACK_TIME_ms      10
#define MANUAL_2DAEC_CALLBACK_TIME_ms   10
#define MANUAL_3D_CALLBACK_TIME_ms      10
#define MANUAL_3DAEC_CALLBACK_TIME_ms   10

// Definizione dei Timeout (da trasferire su parametri)
#define FILAMENT_ACTIVATION_TMO_ms      2000
#define DET_2D_PREP_TO_EXPWIN_TMO_ms    5000

// INput parameters for the FilamentSyncSet function
#define FILAMENT_CLEAR_CURRENT false,false
#define FILAMENT_SET_CURRENT   true,false

#define MAX_TOMO_SAMPLES 30

typedef enum {    
    EXPOSURE_PRE_PULSE=0, //!< Definition of the PRE PULSE code in the sequence
    EXPOSURE_MAIN_PULSE=1, //!< Definition of the MAIN PULSE code in the sequence
    EXPOSURE_TOMO_PULSE=2,//!< Definition of the TOMO PULSE code in the sequence
}_EXPOSURE_PULSE_TYPE_t;


typedef enum {    
    EXPOSURE_2D_MANUAL=0,
    EXPOSURE_2D_AEC=1,        
    EXPOSURE_3D_MANUAL=2,
    EXPOSURE_3D_AEC=3,
    EXPOSURE_INVALID,        
}_EXPOSURE_MODE_t;

typedef enum {
    EXPOPT_USE_GRID = 0x1,//!< The Exposure uses the Grid device
    EXPOPT_USE_DETECTOR = 0x2,//!< The Exposure uses the Detector sichronization signals
    EXPOPT_USE_HS_STARTER = 0x4, //!< The Exposure activates the High Speed rotation
    EXPOPT_USE_FILAMENT_SYNC = 0x8, //!< The Exposure module uses the SYNC digital signals to activate the Filament current
    EXPOPT_TIMEOUT_ADMITTED = 0x10, //!< This option allows the exposure to terminates in timeout without generating an error condition
}_EXPOSURE_OPTIONS_t;

typedef enum {
    DGN_ANODIC     = 0x1,
    DGN_VBUS       = 0x2,
    DGN_VSENS      = 0x4,
    DGN_TMO        = 0x8,
    DGN_STARTER_OK = 0x10,                    
}_EXPOSURE_DGN_OPTIONS_t;

typedef struct exposure_dgn{    
    _EXPOSURE_DGN_OPTIONS_t options;
    float min_vbus; //!< The minimum value of the expected vbus (nominal 560V))
    float min_kv;   //!< The minimum value of the expected kV value
    float max_kv;   //!< The maximum value of the expected kV value
    unsigned char  min_anodic; //!< The minimum value of the expected Anodic current
    unsigned char  max_anodic; //!< The maximum value of the expected Anodic current   
}_EXPOSURE_DGN_t;


typedef enum {
    EXPERR_NONE = 0,    
    EXPERR_BUTTON_RELEASE,  //!< The X-Ray enable input signal is early released
    EXPERR_STARTER_BUSY,    //!< The Starer cannot complete a previous execution command
    EXPERR_STARTER_FAULT,   //!< The Starer is in Fault condition
    EXPERR_STARTER_CMD_FAULT,   //!< The Starter Command Call failed 
    EXPERR_STARTER_TMO,     //!< The Starer cannot reach the expected speed in the expected time
    EXPERR_FILAMENT_TMO,    //!< The Filament didn't activated the focus in the expected time
    EXPERR_EXPWIN_TMO,      //!< Timeout waiting the Exposure Window from the Detector
    EXPERR_INTEGRATOR_TMO,  //!< Timeout Integrator 
            
}_EXPOSURE_ERRORS_t;


typedef struct exposure_result{    
    _EXPOSURE_MODE_t   exposure_mode; //!< The exposure mode of the sequence
    _EXPOSURE_ERRORS_t code;    //!< Error condition
    
    bool           pre_executed;    //!< Set if a pre pulse has been executed
    unsigned short dmAs_pre;        //!< Total mAs exposed in the pre pulse    
    unsigned short time_pre_ms;     //!< Total exposed time in ms for the pre pulse
    
    bool           pulse_executed;    //!< Set if a pre pulse has been executed
    unsigned short dmAs_pulse;      //!< Total mAs exposed in the main pulse or th sum of exposed Tomo pulses   
    unsigned short time_pulse_ms;   //!< Total exposed time in ms for the main pulse

    unsigned short dmAs_total;      //!< Total mAs exposed both for pre pulse and main pulse or tomo pulses

    bool           tomo_executed;    //!< Set if tomo pulses have been executed
    unsigned short tomo_ms[MAX_TOMO_SAMPLES];     //!< Vector of Tomo pulse time
    unsigned char  tomo_samples;    //!< Number of available Tomo pulse time samples

}_EXPOSURE_RESULT_t;


typedef struct pulse_data{
    struct gen_s{
        bool  validated;    //!< The pulse data are valid for exposure
        unsigned short dkv; //!< Kv for the pulse in 0.1 kV units
        bool sw1;           //!< Main Switch 1 requested status
        bool sw2;           //!< Main Switch 2 requested status        
    }generator;
    
    struct mas_s{
        bool  validated;        //!< The pulse data are valid for exposure
        unsigned short dmas;    //!< Integrator mAs in 0.1 mas unit
        unsigned short tmo_ms; //!< Integrator Timeout ms
    }integrator;    
}_PULSE_DATA_t;    

typedef struct tomo_data{
   bool  validated; 
   int tomo_skips;     //!< tomo samples to be skip for the Tube aligning
   int tomo_pulses;    //!< tomo samples to be exposed
}_TOMO_DATA_t;    

    
typedef struct exposure_data{    
    _EXPOSURE_MODE_t mode;      
    _EXPOSURE_OPTIONS_t options;
    _EXPOSURE_DGN_t diagnostic;
    _EXPOSURE_RESULT_t result;
    _PULSE_DATA_t pre_pulse;
    _PULSE_DATA_t main_pulse;
    _PULSE_DATA_t tomo_pulse;
    _TOMO_DATA_t  tomo_data;    
   
}_EXPOSURE_DATA_t;
    


typedef struct exposure_io{    
    struct grid_s{
        bool grid_start;   //!< Activation Grid signal 
        bool grid_use;     //!< Enable the Grid signals to control the HV Enable status line
        bool grid_enable;  //!< Grid Enable/Disable the HV enable line (inversion direction feedback))
    }grid;
    
    struct detector_s{
        bool det_prep;     //!< Synch Out to the generator (usually called prep))
        bool det_expwin;   //!< Synch In from detector: integration window signal (usually called Exposure Window)
        bool det_hvon;     //!< Output signal activated when start the x-ray emission (kV Output present)
    }detector;
    
    struct filsync_s{
        bool o1;   //!< Filament level activation bit 0
        bool o2;   //!< Filament level activation bit 1
        bool i1;  //!< Filament activation feedback bit 0
        bool i2;  //!< Filament activation feedback bit 1
    }filament;
    
    bool xray_request;      //!< Status of the Xray request coming from the Master software and the X-RAY request button
    
}_EXPOSURE_GPIO_t;

typedef enum {
    EXPSTAT_NONE = 0,
    EXPSTAT_INITIALIZATION,
    EXPSTAT_STARTER_PREPARATION,
    EXPSTAT_PREPARATION,
    EXPSTAT_AEC,            
    EXPSTAT_WAIT_DATA,
    EXPSTAT_PULSE,
    EXPSTAT_COMPLETED,           
}_EXPOSURE_STATUS_t;


typedef struct exposure_seq{    
    bool sequence_running;    
    unsigned short scheduled_tmo_ms;
    unsigned short delay;
    bool  completed_event; //!< The Sequence have been completed
}_EXPOSURE_SEQ_t;



typedef struct exposure{
    _EXPOSURE_STATUS_t status;
    _EXPOSURE_DATA_t   expdata;    
    _EXPOSURE_GPIO_t   gpio;    //!< Status of the gpipo related with the module
    _EXPOSURE_SEQ_t    sequence; //!< Sequence management
}_EXPOSURE_Struct_t;


ext volatile _EXPOSURE_Struct_t EXPOSURE_Data;


/**
 * Module Initialization
 */
ext void ExposureInit (void);
ext bool ExposureStart(void);
ext void ExposureSequenceCompleted(void);
ext void ExposureInvalidateSequence(void);


// Funzioni dedicate alla gestione delle sequenze
ext void FilamentSyncSet(bool o1, bool o2);
ext void FilamentSyncGet(void);
ext void SetDetPrep(bool stat);
ext void SetDetHvon(bool stat);
ext void SetGridStart(bool stat);
ext void SetGridUse(bool stat);
ext bool GetEW(void); 
ext bool GetXrayRequest(void);

ext void Exposure2DManualSequenceInitialization(TC_TIMER_STATUS status, uintptr_t context);
ext void Exposure2DAecSequenceInitialization(TC_TIMER_STATUS status, uintptr_t context);
ext void Exposure3DManualSequenceInitialization(TC_TIMER_STATUS status, uintptr_t context);
ext void Exposure3DAecSequenceInitialization(TC_TIMER_STATUS status, uintptr_t context);


// End Module Definition
#endif 
    