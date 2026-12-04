#define _GENERATOR_C

#include "application.h"
#include "generator.h"


static bool  GeneratorHvrefSetG1(unsigned short value );
static bool  GeneratorHvrefSetG2(unsigned short value );
static float GeneratorHvsensToKv(bool convert);
    

#define HVREF_SHTD     0x00
#define HVREF_RUN      0x10
#define HVREF_GAINx1   0x20
#define HVREF_GAINx2   0x00


#define MSW1_ON true
#define MSW1_OFF false

#define MSW2_ON true
#define MSW2_OFF false

static _GENERATOR_Struct_t GENERATOR_Data;





/**
 * Convertion function from the Sampled Main transformer sensing signal
 * to the kV value.
 * 
 * The Conversion formula is based on the following hardware data:
 * + Secondary to Sensing ratio = 87;
 * + Vfeedback = [(Vo/87) - 1.4] where 1.4V is due to the input diodes forward voltage;
 * + Vuc = Vfeedbak * 0.00566 where 0.00566 is the resistor partition to the uC input; 
 * 
 * The Valid output range is from 20kV to 49kV hence the converted voltage
 * at the input of the uC is:
 * 
 * + Vuc(20kV) = 1.29V
 * + Vuc(49kV) = 3.17V
 * 
 * The 3.3V is used as the uC ADC (ADC1 channel) reference.
 * 
 * + N * 3.3 / 65536 = Vuc = 0.00566 * Vo/87 , neglecting the diode vf here
 * + Vo = 87 * N * 3.3 / (0.00566 * 65536) = 0.774 * N
 * 
 * 
 * @note a calibration conversion coefficient may be used here
 * 
 * 
 * @param convert: forces to convert a new ADC input. If false, the last 
 * calibrated value is returned
 *   
 * @return  the last calibrated value of the equivalent kV
 */
float GeneratorHvsensToKv(bool convert){
    if(convert){
        GENERATOR_Data.sensing.hvbus_dac = ADC1_ConversionResultGet();
        GENERATOR_Data.sensing.kvsens = (float) GENERATOR_Data.sensing.hvbus_dac * 0.774;
    }
    
    return  GENERATOR_Data.sensing.kvsens;
}

/**
 * This callback is called every 5ms when the signal  uC_HVENA_STATUS is ON.
 * 
 * @remark The timer reset whenever the signal uC_HVENA_STATUS goes off 
 * and remain in Stop. This guarantee that ad the rising edge of the input signal, 
 * the timer will expires exactly after 5ms. 
 *  
 * This function is used to monitor exposure related signals like HV BUS, HV FEEDBACK 
 * during the exposure, but only when the hvena signal actually is ON.
 * 
 * Due to grid disable signal, during the exposure the kv output may pulse:
 * the monitor shall be valid only when the kV is ON and after 5ms of the kv rising 
 * edge (to prevent wrong low level measurements).
 * 
 * Configurazione Necessaria:
 * + Pin uC_HVENA_STATUS: EIC5, asynchronous, High Level Status, Abilita eventi
 * + EVSYS CHannel 1: associato ad EIC 5, ASYNCHRONOUS, NO LEVEL
 * + TCC0-EV0: Count on active status
 * + TCC0-EV1: Start Restart
 * 
 * @param status
 * @param context
 */
static void TCC0_HVENA_FEEDBACK_5ms_Callback( uint32_t status, uintptr_t context ){
   
    // Rilevamento kV
   GeneratorHvsensToKv(true); // Acquisisce un nuovo campione di kV
   
   // Rilevamento Anodica
    
}




void GeneratorInit(void){
    
    
    // ADC0 Viene utilizzato per monitorare il livello della tensione di BUS.
    // La lettura avviene con una media di 16 campioni ogni 400us per campione 
    // per un tempo totale di conversione pari a 6.4ms 
    ADC0_Enable();
    ADC0_ConversionStart();
    
    // ADC 1 Viene utilizzato per monitorare il livello dei kV generati durante
    // le sequenze di esposizione.  La lettura avviene con una media di 16 campioni 
    // ogni 100us per campione  per un tempo totale di conversione pari a 1.6ms 
    ADC1_Enable();
    ADC1_ConversionStart();
    
    // TCC0 viene utilizzato per monitorare le grandezze durante esposizione.
    // Viene Attivato (e retriggerato) via hardware dal segnale uC_HVENA_STATUS
    // atraverso i canali EIC e EVSYS. Vedere il commento sulòla callback per i dettagli
    TCC0_TimerCallbackRegister(TCC0_HVENA_FEEDBACK_5ms_Callback,0 );
    TCC0_TimerStart();
    
   
    
    // Azzeramento Vreference: uso tutt'e due le funzioni 
    // cosi il compilatore non genera errori se una delle due non verà usata
    GeneratorHvrefSetG1(0);
    GeneratorHvrefSetG2(0);    
    GeneratorSetKvRef(0);
    
    // Disabilita segnale di attivazione kV out
    GeneratorSetHVEna(false); 
    GetHVEnaFeedback();
    
    // Spegne i coils dello scambio primari sul generatore per ridurre la corrente assorbita
    GeneratorSetMainSwitches(MSW1_OFF, MSW2_OFF);
    
}

/**
 * This function set the externa dac 4821 to the 
 * requested value with Gain = 1.
 * 
 * The Maximum output voltage will be 2.048V
 * 
 * @param value = digital value [0:4095]
 * 
 * @return 
 */
bool  GeneratorHvrefSetG1(unsigned short value ){
    unsigned char buffer[2];
    bool result = false;
    
    buffer[0] = HVREF_GAINx1|HVREF_RUN;
    buffer[0] |= (unsigned char)  ((value & 0x0F00) >> 8);
    buffer[1] =  (unsigned char)  (value & 0x00FF);
 
    uC_CS_Clear();
    result = SERCOM4_SPI_Write((void*) buffer, 2);
    uC_CS_Set();  
    
    return result;
}

/**
 * This function set the externa dac 4821 to the 
 * requested value with Gain = 2.
 * 
 * The Maximum output voltage will be 4.096V
 * 
 * @param value = digital value [0:4095]
 * @return 
 */
bool  GeneratorHvrefSetG2(unsigned short value ){
    unsigned char buffer[2];
    bool result = false;
    
    buffer[0] = HVREF_GAINx2|HVREF_RUN;
    buffer[0] |= (unsigned char)  ((value & 0x0F00) >> 8);
    buffer[1] =  (unsigned char)  (value & 0x00FF);
 
    uC_CS_Clear();
    result = SERCOM4_SPI_Write((void*) buffer, 2);
    uC_CS_Set();  
    
    return result;
}

/**
 * This function provides a calibration correction factor to be applied to the 
 * DAC calculation. This factor may depend by the taarget kV.
 * 
 * @param kv
 * @return 
 */
float GeneratorHVCorrectionFactor(float kv ){
    
    // To Be Done
    return 1;
}

/**
 * This function set the Vreference of the UC3841 
 * to the value corrispondent to the desidered output HV voltage.
 * 
 * 
 * + Nsec/Nsens = 87
 * + Vreference_3841 = (Vfeedback - 1.4) * 8.32 / 1000 (Input voltage divisor network)
 * + Vreference_3841 = [(Vo/87) - 1.4] * [8.32 / 1000] 
 * + Vdac = N/1000 (Gain = 2)
 * + Vreference_3841 = 2 * Vdac = (2*N/1000);
 * 
 * N = Vreference_3841 * 1000 / 2 = (Vo/87 - 1.4) * 8.32 / 2 
 * N = (Vo / 20,91 - 5,82)
 * 
 * @param kv: target output voltage (kV)
 * @return 
 */
bool GeneratorSetKvRef(float kv ){
    
    // Calcolo N con DAC Gain = 2 e con eventuale correzione introdotta da calibrazione;
    GENERATOR_Data.refrence.n_vref = (unsigned short) (GeneratorHVCorrectionFactor(kv) * ((kv * 1000 / 20.91) - 5.82));    
    GENERATOR_Data.refrence.vref_uc3841 = 2 * (float) GENERATOR_Data.refrence.n_vref/1000;
    GENERATOR_Data.refrence.kvref = kv;
    
    return GeneratorHvrefSetG2(GENERATOR_Data.refrence.n_vref);
}

void GeneratorSetMainSwitches(bool sw1, bool sw2){
    // Il segnale è in logica negativa rispetto ai coils del generatore.
    GENERATOR_Data.gpio.main_sw1 = sw1;
    GENERATOR_Data.gpio.main_sw2 = sw2;
    
    if(sw1){ 
        uC_MAIN_SW1_Clear();
        LED_MS1_Set();
    }else{ 
        uC_MAIN_SW1_Set();
        LED_MS1_Clear();
    }
    
    if(sw2){ 
        uC_MAIN_SW2_Clear();
        LED_MS2_Set();
    }else{
        uC_MAIN_SW2_Set();
        LED_MS2_Clear();
    }
    
    return;
}

void GeneratorSetHVEna(bool stat){
    // Il segnale è in logica positiva
    GENERATOR_Data.gpio.hv_enable = stat;
    if(stat){
        uC_HV_ENA_Set();
        LED_HVENA_Set();
    }else{
        uC_HV_ENA_Clear();
        LED_HVENA_Clear();
    }
    
    return;
}

bool GetHVEnaFeedback(void){
    // Il segnale è in logica positiva
    GENERATOR_Data.gpio.hv_enable_feedback = uC_HVENA_STATUS_Get();
    return GENERATOR_Data.gpio.hv_enable_feedback;
}