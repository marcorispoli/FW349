#ifndef _GENERATOR_H    
#define _GENERATOR_H

#include "definitions.h"  
#include "application.h"  

#undef ext
#undef ext_static

#ifdef _GENERATOR_C
    #define ext
    #define ext_static static 
#else
    #define ext extern
    #define ext_static extern
#endif

typedef struct gen_gpio{    
    bool hv_enable_feedback; //!< Read Back the actual enable signal
    bool hv_enable;          //!< Enable signal activation
    bool main_sw1;           //!< Main Switch 1 status
    bool main_sw2;           //!< Main Switch 2 status
}_GEN_GPIO_t;

typedef struct vref{
    unsigned short n_vref; //!< DAC value of the voltage reference 
    float vref_uc3841;   //!< Selected voltage reference (Vref at the TEST POINT to the UC3841)
    float kvref;  //!< Equivalent kV reference (expected on the output)    
}_VREF_Struct_t;

typedef struct sens{
    float hvbus; //!< current detected HV Power Supply (560V nominal))   
    unsigned short hvbus_dac;//!< last converted hv bus
    
    float kvsens;//!< current detected KV sens
    unsigned short kvsens_dac;//!< last converted kv sens
}_SENS_Struct_t;

typedef struct generator_data{
    _VREF_Struct_t refrence; //!< Reference data to generate the expected kV outputs 
    _SENS_Struct_t sensing;  //!< Signal monitoring
    _GEN_GPIO_t    gpio; //!< HArdware IO lines controlling the generator
    
}_GENERATOR_Struct_t;



ext void GeneratorInit (void);
ext bool GeneratorSetKvRef(float kv );

ext bool GetHVEnaFeedback(void);
ext void GeneratorSetHVEna(bool stat);
ext void GeneratorSetMainSwitches(bool sw1, bool sw2);

// End Module Definition
#endif 
    