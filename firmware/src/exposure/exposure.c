#define _EXPOSURE_C

#include "application.h"
#include "exposure.h"
#include "../Protocol/protocol.h"

static void ExposureInvalidate(void);
static bool ExposureTestValidData(void);
static void ExposureResetResult(void);

bool GetXrayRequest(void){
    // Il segnale è in logica negata
    EXPOSURE_Data.gpio.xray_request = !uC_SYNC_nREQ_Get();
    return EXPOSURE_Data.gpio.xray_request;
}

bool GetGridEnable(void){
    // Il segnale è in logica positiva
    EXPOSURE_Data.gpio.grid.grid_enable = uC_SYNC_GRID_ENA_Get();
    return EXPOSURE_Data.gpio.grid.grid_enable;
}

bool GetEW(void){
    // Il segnale è in logica positiva
    bool stat = uC_SYNC_EW_Get();
    if(stat != EXPOSURE_Data.gpio.detector.det_expwin) {
        EXPOSURE_Data.gpio.detector.det_expwin = stat;
        if(EXPOSURE_Data.gpio.detector.det_expwin) LED_EW_Set();
        else LED_EW_Clear();
    }
    
    
    return EXPOSURE_Data.gpio.detector.det_expwin;
}

void SetGridStart(bool stat){
    // Il segnale è in logica positiva
    EXPOSURE_Data.gpio.grid.grid_start = stat;
    if(stat){
        uC_SYNC_START_GRID_Set();
        LED_GRID_Set();
    }else{ 
        uC_SYNC_START_GRID_Clear();
        LED_GRID_Clear();
    }
    return;
}

void SetGridUse(bool stat){
    // Il segnale è in logica positiva
    EXPOSURE_Data.gpio.grid.grid_use = stat;
    if(stat) uC_USE_GRID_Set();
    else uC_USE_GRID_Clear();
    return;
}

void SetDetPrep(bool stat){
    // Il segnale è in logica positiva
    EXPOSURE_Data.gpio.detector.det_prep = stat;
    if(stat){ 
        LED_PREP_Set();
        uC_SYNC_PREP_Set();
    }else{
        LED_PREP_Clear();
        uC_SYNC_PREP_Clear();
    }
    return;
}

void SetDetHvon(bool stat){
    // Il segnale è in logica positiva
    EXPOSURE_Data.gpio.detector.det_hvon = stat;
    if(stat){ 
       // LED_HVON_Set();
        uC_SYNC_HVON_Set();
    }else{
       // LED_HVON_Clear();
        uC_SYNC_HVON_Clear();
    }
    return;
}


void ExposureInit(void){    
    TC4_TimerStop();
    
    EXPOSURE_Data.sequence.sequence_running = false;
    
    // Spegne il filamento di esposizione 
    FilamentSyncSet(FILAMENT_CLEAR_CURRENT);
    
    // Aggiorna lo stato dei segnali di sincronismo 
    FilamentSyncGet();
    
    // Inizializzazione GPIOs
    SetDetHvon(false);
    SetDetPrep(false);
    SetGridUse(false);
    SetGridStart(false);
    GetGridEnable();
    GetXrayRequest();
    GetEW();
    
    LED_EXP_Clear();
    
    ExposureInvalidate();
    
    // INizializzazione registri di protocollo CAN
    SystemStatusRegister.exposure_activated = 0;
    SystemStatusRegister.exposure_completed = 0;
    SystemStatusRegister.request_aec = 0;
    encodeStatusRegister(&SystemStatusRegister);
     
    ExposureResetResult();
    
}

void rtcExposure15msCallback(void){
    
}





/**
 * \ingroup ExposureInternalInterface
 * 
 * This command Activates the Outputs of the External digital interface with the Filament device.
 *
 * The external outputs are dedicated to the Filament synchronization.
 * + The Output O1 (differential line output 1) activates the Filament;
 * + The Output O2 (differential line output 2) is not yet assigned to a function;
 * 
 * @remark The Filament current value should be pre loaded into the filament device
 * during the exposure preparation by the Master (MCPU) Software, before the execution of the 
 * dedicated pulse.
 * 
 * The filament will acknowledge the filament activation status with the differential Input1.
 * 
 * @remark The differential Input1 is cleared by the Filament as soon as the Output1 changes. 
 * After the Output should change, a delay should be applied before polling the Input 1 signal status.
 * 
 * @param o1 status of the SYNC OUTPUT 1 DIFFERENTIAL LINE
 * @param o2 status of the SYNC OUTPUT 2 DIFFERENTIAL LINE
 */ 
void FilamentSyncSet(bool o1, bool o2){
    EXPOSURE_Data.gpio.filament.o1 = o1;
    EXPOSURE_Data.gpio.filament.o2 = o2;
    
    if(o1) uC_EXT_OUT1_Set();
    else uC_EXT_OUT1_Clear();
    
    if(o2) uC_EXT_OUT2_Set();
    else uC_EXT_OUT2_Clear();
   
    
    return;
}

/**
 * \ingroup ExposureInternalInterface
 * 
 * This command Gets the current status of the Input 1 and Input 2 
 * differential lines
 *
 * The external Input2 and Input 2 are dedicated to the Filament synchronization.
 * + The Input 1 (differential line input 1) is the feedback of the filament activation.
 * + The Input 2 is to be assigned yet
 * 
 * @remark The Filament current value corresponding with the levels should be pre loaded into the filament device
 * during the exposure preparation by the Master (MCPU) Software, before the execution of the 
 * dedicated pulse.
 *  
 * @remark The level 1 should be dedicated to the first pulse of the sequence rather
 * the level 2 should be dedicated to the second pulse of the exposure sequence.
 * 
 * The filament will acknowledge the filament ready status with the differential Input1.
 * 
 * @remark The differential Input1 is cleared by the Filament as soon as the Outputs changes its status.
 * After the Output should change, a delay should be used before polling the Input1 signal status.
 */
void FilamentSyncGet(void){
    EXPOSURE_Data.gpio.filament.i1 = uC_EXT_IN1_Get();
    EXPOSURE_Data.gpio.filament.i2 = uC_EXT_IN2_Get();    
}


void ExposureInvalidate(void){

    EXPOSURE_Data.expdata.mode = EXPOSURE_INVALID;
    
    EXPOSURE_Data.expdata.pre_pulse.generator.validated = false;
    EXPOSURE_Data.expdata.pre_pulse.integrator.validated = false;
    
    EXPOSURE_Data.expdata.main_pulse.generator.validated = false;
    EXPOSURE_Data.expdata.main_pulse.integrator.validated = false;
    
    EXPOSURE_Data.expdata.tomo_pulse.generator.validated = false;
    EXPOSURE_Data.expdata.tomo_pulse.integrator.validated = false;

    EXPOSURE_Data.expdata.tomo_data.validated = false;
     
}


bool ExposureTestValidData(void){
    switch(EXPOSURE_Data.expdata.mode){
        case EXPOSURE_2D_MANUAL:
            return (EXPOSURE_Data.expdata.main_pulse.generator.validated) &&  (EXPOSURE_Data.expdata.main_pulse.integrator.validated);
            break;
            
        case EXPOSURE_2D_AEC:
            return (EXPOSURE_Data.expdata.pre_pulse.generator.validated) &&  (EXPOSURE_Data.expdata.pre_pulse.integrator.validated);
            break;
            
        case EXPOSURE_3D_MANUAL:
            return (
                    (EXPOSURE_Data.expdata.tomo_pulse.generator.validated) &&
                    (EXPOSURE_Data.expdata.tomo_pulse.integrator.validated) &&
                    (EXPOSURE_Data.expdata.tomo_data.validated)
                    );
            break;
            
            
        case EXPOSURE_3D_AEC:
            return (
                    (EXPOSURE_Data.expdata.pre_pulse.generator.validated) &&
                    (EXPOSURE_Data.expdata.pre_pulse.integrator.validated) &&
                    (EXPOSURE_Data.expdata.tomo_data.validated)
                    );
            break;
            
        default:
            return false;
    }
    return false;
}

void ExposureResetResult(void){
    
     // Inizializza il blocco risultato
    EXPOSURE_Data.expdata.result.code = EXPERR_NONE;
    EXPOSURE_Data.expdata.result.exposure_mode = EXPOSURE_INVALID;
    
    EXPOSURE_Data.expdata.result.pre_executed = false;
    EXPOSURE_Data.expdata.result.dmAs_pre = 0;
    EXPOSURE_Data.expdata.result.time_pre_ms = 0;

    EXPOSURE_Data.expdata.result.pulse_executed = false;
    EXPOSURE_Data.expdata.result.dmAs_pulse = 0;
    EXPOSURE_Data.expdata.result.time_pulse_ms = 0;
    
    EXPOSURE_Data.expdata.result.dmAs_total = 0;
    
    EXPOSURE_Data.expdata.result.tomo_executed = false;    
    for(int i=0; i< MAX_TOMO_SAMPLES;i++) EXPOSURE_Data.expdata.result.tomo_ms[i] = 0;
    EXPOSURE_Data.expdata.result.tomo_samples = 0;
    
    // Compila i registri di stato per i risultati
    ExposureResultInfoRegister.executed_code = (unsigned char) EXPERR_NONE;
    ExposureResultInfoRegister.executed_mode = (unsigned char) EXPOSURE_INVALID;
    ExposureResultInfoRegister.main_pulse = 0;
    ExposureResultInfoRegister.pre_pulse = 0;
    ExposureResultInfoRegister.tomo_pulse = 0;
    
    ExposureResultPreRegister.dmas_integrated_H = 0;
    ExposureResultPreRegister.dmas_integrated_L = 0;
    ExposureResultPreRegister.mas_time_H = 0;
    ExposureResultPreRegister.mas_time_L = 0;
    
    ExposureResultPulseRegister.dmas_integrated_H = 0;
    ExposureResultPulseRegister.dmas_integrated_L = 0;
    ExposureResultPulseRegister.mas_time_H = 0;
    ExposureResultPulseRegister.mas_time_L = 0;
    
    ExposureResultPulseRegister.dmas_integrated_H = 0;
    ExposureResultPulseRegister.dmas_integrated_L = 0;
    ExposureResultPulseRegister.mas_time_H = 0;
    ExposureResultPulseRegister.mas_time_L = 0;
    
    ExposureResultTomoPulseRegister.dmas_integrated_H = 0;
    ExposureResultTomoPulseRegister.dmas_integrated_L = 0;
    ExposureResultTomoPulseRegister.mas_time_H = 0;
    ExposureResultTomoPulseRegister.mas_time_L = 0;
    
    encodeStatusRegister(&ExposureResultInfoRegister);
    encodeStatusRegister(&ExposureResultPreRegister);
    encodeStatusRegister(&ExposureResultPulseRegister);
    encodeStatusRegister(&ExposureResultTomoPulseRegister);
}

bool ExposureStart(void){    
    
    // Controlla i dati che siano caricati
    if(!ExposureTestValidData()) return false;
    
    // Reset thel blocco risultato
    ExposureResetResult();
   
    
    // Attiva la callback relativa all'esposizione in corso
    switch(EXPOSURE_Data.expdata.mode){
        case EXPOSURE_2D_MANUAL:
            TC4_TimerCallbackRegister( Exposure2DManualSequenceInitialization, 0 );            
            // Attiva La prima callback della serie
            EXPOSURE_Data.sequence.scheduled_tmo_ms = 10;
            TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms)); 
            break;
       
        case EXPOSURE_2D_AEC:
            TC4_TimerCallbackRegister( Exposure2DAecSequenceInitialization, 0 );            
            EXPOSURE_Data.sequence.scheduled_tmo_ms = 10;
            TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms)); 
            break;
        case EXPOSURE_3D_MANUAL:
            TC4_TimerCallbackRegister( Exposure3DManualSequenceInitialization, 0 );
            EXPOSURE_Data.sequence.scheduled_tmo_ms = 10;
            TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms)); 
            break;
        case EXPOSURE_3D_AEC:
            TC4_TimerCallbackRegister( Exposure3DAecSequenceInitialization, 0 );
            EXPOSURE_Data.sequence.scheduled_tmo_ms = 10;
            TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms)); 
            break;
        default : return false;
    }
    
    EXPOSURE_Data.expdata.result.exposure_mode =  EXPOSURE_Data.expdata.mode;
    
    // PArte lo scheduler con il periodo relativo    
    TC4_TimerStart();    
    TC4_TimerCommandSet(1);
    
    // Can Bus status register set
    SystemStatusRegister.exposure_activated = 1;
    SystemStatusRegister.exposure_completed = 0;
    SystemStatusRegister.request_aec = 0;  
    encodeStatusRegister(&SystemStatusRegister);
    
    LED_EXP_Set();
    EXPOSURE_Data.sequence.sequence_running = true;
    return true;
}

void ExposureSequenceCompleted(void){
    
    ExposureResultInfoRegister.executed_mode = EXPOSURE_Data.expdata.result.exposure_mode;
    ExposureResultInfoRegister.executed_code = EXPOSURE_Data.expdata.result.code;
    
    // Copia tutti i risultati nei registeri
    if(EXPOSURE_Data.expdata.result.pre_executed){
        ExposureResultInfoRegister.pre_pulse = 1;
        ExposureResultPreRegister.dmas_integrated_H =  (unsigned char) (EXPOSURE_Data.expdata.result.dmAs_pre >> 8);
        ExposureResultPreRegister.dmas_integrated_L =  (unsigned char) (EXPOSURE_Data.expdata.result.dmAs_pre & 0x00FF);
        
        ExposureResultPreRegister.mas_time_H =  (unsigned char) (EXPOSURE_Data.expdata.result.time_pre_ms >> 8);
        ExposureResultPreRegister.mas_time_L =  (unsigned char) (EXPOSURE_Data.expdata.result.time_pre_ms & 0x00FF);
        encodeStatusRegister(&ExposureResultPreRegister);
    }
        
    if(EXPOSURE_Data.expdata.result.pulse_executed){
        ExposureResultInfoRegister.main_pulse = 1;
        ExposureResultPulseRegister.dmas_integrated_H =  (unsigned char) (EXPOSURE_Data.expdata.result.dmAs_pulse >> 8);
        ExposureResultPulseRegister.dmas_integrated_L =  (unsigned char) (EXPOSURE_Data.expdata.result.dmAs_pulse & 0x00FF);
        
        ExposureResultPulseRegister.mas_time_H =  (unsigned char) (EXPOSURE_Data.expdata.result.time_pulse_ms >> 8);
        ExposureResultPulseRegister.mas_time_L =  (unsigned char) (EXPOSURE_Data.expdata.result.time_pulse_ms & 0x00FF);
        encodeStatusRegister(&ExposureResultPulseRegister);
    }
    
    if(EXPOSURE_Data.expdata.result.tomo_executed){
        ExposureResultInfoRegister.tomo_pulse = 1;
        
    }
    
    encodeStatusRegister(&ExposureResultInfoRegister);
    
    // Can Bus status register set
    SystemStatusRegister.exposure_activated = 0;
    SystemStatusRegister.request_aec = 0;
    SystemStatusRegister.exposure_completed = 1;
    encodeStatusRegister(&SystemStatusRegister);

    // Restituisce il command completed code
    MET_Can_Protocol_returnCommandExecuted((unsigned char) EXPOSURE_Data.expdata.result.code, ((REGISTER_STRUCT_t*)&SystemStatusRegister)->d2);
    LED_EXP_Clear();
    EXPOSURE_Data.sequence.sequence_running = false;
    
    // Invalida tutti i dati dell'ultima esposizione per obbligare il Master a ricaricarli per sicurezza
    ExposureInvalidate();
    return;
}