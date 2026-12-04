#define _EXP2D_C

#include "application.h"
#include "exposure.h"
#include "../starter/starter.h"
#include "../masmeter/mas.h"
#include "../generator/generator.h"

// Trasforma il tempo da ms in numero di chiamate della callback
#define SCHEDULE_MS_TO_TICK(ms) ((unsigned short) ((float) ms / (float) EXPOSURE_Data.sequence.scheduled_tmo_ms))
static void Mas2DIntegratorCallback_Overflow(bool tmo, unsigned short dmas, unsigned short time_ms);
static void Exposure2DEarlyCompleted(_EXPOSURE_ERRORS_t code);

void static Step2DStarterInitialization(TC_TIMER_STATUS status, uintptr_t context);
void static Step2DWaitStarterBusy(TC_TIMER_STATUS status, uintptr_t context);
void static Step2DStarterActivation(TC_TIMER_STATUS status, uintptr_t context);
void static Step2DStarterSpeedOk(TC_TIMER_STATUS status, uintptr_t context);
void static Step2DFilamentPreparation(TC_TIMER_STATUS status, uintptr_t context);
void static Step2DFilamentReady(TC_TIMER_STATUS status, uintptr_t context);
void static Step2DDetectorPreparation(TC_TIMER_STATUS status, uintptr_t context);
void static Step2DDetectorExpwin(TC_TIMER_STATUS status, uintptr_t context);
void static Step2DStartXray(TC_TIMER_STATUS status, uintptr_t context);
void static Step2DExecutingXray(TC_TIMER_STATUS status, uintptr_t context);

void static Step2DSequenceCompleted(TC_TIMER_STATUS status, uintptr_t context);

/**
 * FASI DI ESPOSIZIONE 
 * 
 * 
 * 
 */
void Exposure2DManualSequenceInitialization(TC_TIMER_STATUS status, uintptr_t context){
    
    // Inizializzazione dell'evento di sequenca completata
    EXPOSURE_Data.sequence.completed_event = false;
    
    // Imposta subito lo stato dello scambio primari
    // Meglio avere il relay già pronto sul primario corretto
    GeneratorSetMainSwitches(EXPOSURE_Data.expdata.main_pulse.generator.sw1, EXPOSURE_Data.expdata.main_pulse.generator.sw2);
    
    // Lancia la sequenza di inizializzazione Anode Starter
    EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
    TC4_TimerCallbackRegister( Step2DStarterInitialization, 0 ); 
    EXPOSURE_Data.sequence.delay = 0;
    
    TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
    TC4_TimerStart();    
    TC4_TimerCommandSet(1);
}


void Step2DStarterInitialization(TC_TIMER_STATUS status, uintptr_t context){
    
    // Controllo sul pulsante raggi premuto
    if(!GetXrayRequest()){
       Exposure2DEarlyCompleted(EXPERR_BUTTON_RELEASE);
       return; 
    }
    
    // Starter In Fault Condition
    if(StarterIsFault()){ 
        Exposure2DEarlyCompleted(EXPERR_STARTER_FAULT);
        return;
    }

    // Verifica se un comando è in corso di esecuzione
    if(StarterIsBusy()){
        EXPOSURE_Data.sequence.scheduled_tmo_ms = 100;
        TC4_TimerCallbackRegister( Step2DWaitStarterBusy, 0 ); 
        EXPOSURE_Data.sequence.delay = SCHEDULE_MS_TO_TICK(StarterGetExecutionTimoutMs());            
    }else{
        EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
        TC4_TimerCallbackRegister( Step2DStarterActivation, 0 ); 
        EXPOSURE_Data.sequence.delay = 0;
    }

    
    TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
    TC4_TimerStart();    
    TC4_TimerCommandSet(1);
}

void Step2DWaitStarterBusy(TC_TIMER_STATUS status, uintptr_t context){
    
    if(EXPOSURE_Data.sequence.delay) EXPOSURE_Data.sequence.delay--;
    
    // Controllo sul pulsante raggi premuto
    if(!GetXrayRequest()){
       Exposure2DEarlyCompleted(EXPERR_BUTTON_RELEASE);
       return; 
    }
    
    // Verifica sempre il Fault
    if(StarterIsFault()){ 
        Exposure2DEarlyCompleted(EXPERR_STARTER_FAULT);
        return;
    }
            
    // Starter activation timeout
    if(!EXPOSURE_Data.sequence.delay){
        Exposure2DEarlyCompleted(EXPERR_STARTER_BUSY);
        return;
    }
          
    // Busy condition terminata, si può finalmente lanciare lo starter           
    if(!StarterIsBusy()){
        EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
        TC4_TimerCallbackRegister( Step2DStarterActivation, 0 ); 
        EXPOSURE_Data.sequence.delay = 0;
        TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
        TC4_TimerStart();    
        TC4_TimerCommandSet(1);
        return;
    }
        
    TC4_TimerStart();    
}

void Step2DStarterActivation(TC_TIMER_STATUS status, uintptr_t context){
    int ris;
    
    // Esegue il comando richiesto dalle options.
    if(EXPOSURE_Data.expdata.options & EXPOPT_USE_HS_STARTER) ris = StarterActivateHsRun();
    else ris = StarterActivateLsRun();

    // Il comando è fallito
    if(ris < 0){
       Exposure2DEarlyCompleted(EXPERR_STARTER_CMD_FAULT);
       return;
    }

    EXPOSURE_Data.sequence.scheduled_tmo_ms = 100;
    TC4_TimerCallbackRegister( Step2DStarterSpeedOk, 0 ); 
    EXPOSURE_Data.sequence.delay = SCHEDULE_MS_TO_TICK(StarterGetExecutionTimoutMs()); 
        
    TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
    TC4_TimerStart();    
    TC4_TimerCommandSet(1);
}



void Step2DStarterSpeedOk(TC_TIMER_STATUS status, uintptr_t context){
    
    if(EXPOSURE_Data.sequence.delay) EXPOSURE_Data.sequence.delay--;

    // Controllo sul pulsante raggi premuto
    if(!GetXrayRequest()){
       Exposure2DEarlyCompleted(EXPERR_BUTTON_RELEASE);
       return; 
    }
    
    // Verifica sempre il Fault
    if(StarterIsFault()){ 
        Exposure2DEarlyCompleted(EXPERR_STARTER_FAULT);
        return;
    }

    // Starter activation timeout
    if(!EXPOSURE_Data.sequence.delay){
        Exposure2DEarlyCompleted(EXPERR_STARTER_TMO);
        return;
    }

    // Ha raggiunto la velocità attesa
    if(StarterGetSpeedOk()){
        EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
        TC4_TimerCallbackRegister( Step2DFilamentPreparation, 0 ); 
        EXPOSURE_Data.sequence.delay = 0;
        TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
        TC4_TimerStart();    
        TC4_TimerCommandSet(1); 
        return;
    }

    TC4_TimerStart();    
}

void Step2DFilamentPreparation(TC_TIMER_STATUS status, uintptr_t context){

    // Se il filamento non viene sincronizzato passa direttamente alla preparazione del Detector
    if(!(EXPOSURE_Data.expdata.options & EXPOPT_USE_FILAMENT_SYNC)){
        EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
        EXPOSURE_Data.sequence.delay = 0;
        TC4_TimerCallbackRegister( Step2DDetectorPreparation, 0 ); 
        TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
        TC4_TimerStart();    
        TC4_TimerCommandSet(1);            
        return;
    }
    
    // segnalazione alla filamento di attivare il fuoco alla corrente target
    // Notare che tra questo step e il successivo passerà almeno un delay di circa 10ms 
    // che dovrebbero garantire il corretto feedback da parte della filamento.
    FilamentSyncSet(FILAMENT_SET_CURRENT);
    
    EXPOSURE_Data.sequence.scheduled_tmo_ms = 100;
    TC4_TimerCallbackRegister( Step2DFilamentReady, 0 ); 
    EXPOSURE_Data.sequence.delay = SCHEDULE_MS_TO_TICK(FILAMENT_ACTIVATION_TMO_ms);
    
    TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
    TC4_TimerStart();    
    TC4_TimerCommandSet(1);            
}

void Step2DFilamentReady(TC_TIMER_STATUS status, uintptr_t context){

    if(EXPOSURE_Data.sequence.delay) EXPOSURE_Data.sequence.delay--;

    // Controllo sul pulsante raggi premuto
    if(!GetXrayRequest()){
       Exposure2DEarlyCompleted(EXPERR_BUTTON_RELEASE);
       return; 
    }
    
    // Filament activation timeout
    if(!EXPOSURE_Data.sequence.delay){
        Exposure2DEarlyCompleted(EXPERR_FILAMENT_TMO);
        return;
    }
    
    FilamentSyncGet();
    
    // Il Filamento si è sincronizzato correttamente
    if(EXPOSURE_Data.gpio.filament.i1){
        // Chiama la Detector Preparation
        EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
        EXPOSURE_Data.sequence.delay = 0;
        TC4_TimerCallbackRegister( Step2DDetectorPreparation, 0 ); 

        TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
        TC4_TimerStart();    
        TC4_TimerCommandSet(1);                    
        return;
    }    
    
    TC4_TimerStart();    
    
}

void Step2DDetectorPreparation(TC_TIMER_STATUS status, uintptr_t context){
    
    // Verifica presenza sincronismi con il detector
    if(!(EXPOSURE_Data.expdata.options & EXPOPT_USE_DETECTOR)){
        EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
        TC4_TimerCallbackRegister( Step2DStartXray, 0 ); 
        EXPOSURE_Data.sequence.delay = 0;
        TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
        TC4_TimerStart();            
        TC4_TimerCommandSet(1);
        return;
    }
    
    // Attivazione del segnale Detector Prep
    SetDetPrep(true);

    // Impostazione del delay di attesa PREP - EXPOSURE WINDOW
    EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
    TC4_TimerCallbackRegister( Step2DDetectorExpwin, 0 ); 
    EXPOSURE_Data.sequence.delay = SCHEDULE_MS_TO_TICK(DET_2D_PREP_TO_EXPWIN_TMO_ms); 

    TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
    TC4_TimerStart();    
    TC4_TimerCommandSet(1);            

}

void Step2DDetectorExpwin(TC_TIMER_STATUS status, uintptr_t context){
    if(EXPOSURE_Data.sequence.delay) EXPOSURE_Data.sequence.delay--;

    // Controllo sul pulsante raggi premuto
    if(!GetXrayRequest()){
       Exposure2DEarlyCompleted(EXPERR_BUTTON_RELEASE);
       return; 
    }
    
    // Attesa Exposure Window Timeout
    if(!EXPOSURE_Data.sequence.delay){
        Exposure2DEarlyCompleted(EXPERR_EXPWIN_TMO);
        return;
    }
            
    if(GetEW()){
        // Chiama la start x-ray procedure
        EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
        TC4_TimerCallbackRegister( Step2DStartXray, 0 ); 
        EXPOSURE_Data.sequence.delay = 0; 
        TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
        TC4_TimerStart();    
        TC4_TimerCommandSet(1);
        return;
    }
                
    TC4_TimerStart();    
}


void Step2DStartXray(TC_TIMER_STATUS status, uintptr_t context){

    // Attiva la modalità Free sullo starter (No Burst) 
    StarterSetFreeMode(true);
    
    // Attiva l'integratore con i dati di esposizione
    StartIntegrator(EXPOSURE_Data.expdata.main_pulse.integrator.dmas , EXPOSURE_Data.expdata.main_pulse.integrator.tmo_ms, Mas2DIntegratorCallback_Overflow);
    
    // Imposta il riferimento di HVREF: lo scambio primari è già stato impostato all'inizio della sequenza
    GeneratorSetKvRef((float) EXPOSURE_Data.expdata.main_pulse.generator.dkv / 10);
    
    // Attiva la griglia senecessario
    if(EXPOSURE_Data.expdata.options & EXPOPT_USE_GRID){
         SetGridStart(true);
         SetGridUse(true);
    }
    
    // Da il consenso alla salita dei kV
    GeneratorSetHVEna(true);
    
    // Accende (comunque) il segnale HVON
    SetDetHvon(true);
    
    // Rischedula ogni 50ms, non serve essere troppo veloci qui perchè 
    // la terminazione della sequenza avviene sotto interrupt.
    EXPOSURE_Data.sequence.scheduled_tmo_ms = 50;
    TC4_TimerCallbackRegister( Step2DExecutingXray, 0 ); 
        
    TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
    TC4_TimerStart();    
    TC4_TimerCommandSet(1);            

}

void Step2DExecutingXray(TC_TIMER_STATUS status, uintptr_t context){
    
    // Controllo sul pulsante raggi premuto
    if(!GetXrayRequest()){
       Exposure2DEarlyCompleted(EXPERR_BUTTON_RELEASE);
       return; 
    }
    
    // Qui avviene il monitoraggio della fine sequenza
    if(EXPOSURE_Data.sequence.completed_event){
        // C'è stato l'evento di fine sequenza
        EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
        EXPOSURE_Data.sequence.delay = 0; 
        TC4_TimerCallbackRegister( Step2DSequenceCompleted, 0 ); 

        TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
        TC4_TimerStart();    
        TC4_TimerCommandSet(1);                
        return;
    }
        
        
    TC4_TimerStart();       
}

void Step2DSequenceCompleted(TC_TIMER_STATUS status, uintptr_t context){
    // A questo punto ci si arriva o perchè l'integratore ha terminato 
    // o per una sequenza terminata prima dl tempo.
    // In entrambi i casi, il risultato è già stato assegnato al registro del risulato.
    
    // Qui vengono resettate eventuali variabili strettamnte legate alla seqenza 2D
    
    // Viene lanciata la funzione generale di fine sequenza
    ExposureSequenceCompleted();

}


void Exposure2DEarlyCompleted(_EXPOSURE_ERRORS_t code){    
    
    // Viene Fermato il Massmetro e chiamata la funzione di callback per aggiornare il risultato
    // La callback si occupa di metter in sicurezza tutti i parametri di esposizione
    // e di attivare il flag di sequence completed
    StopIntegrator(false, Mas2DIntegratorCallback_Overflow);
    EXPOSURE_Data.expdata.result.code = code;
    
    // Rischedula il Timer per lanciare la callback di completamento
    EXPOSURE_Data.sequence.scheduled_tmo_ms = 1;
    EXPOSURE_Data.sequence.delay = 0; 
    TC4_TimerCallbackRegister( Step2DSequenceCompleted, 0 ); 
                
    TC4_Timer16bitPeriodSet(TC4_PERIOD_ms(EXPOSURE_Data.sequence.scheduled_tmo_ms));
    TC4_TimerStart();    
    TC4_TimerCommandSet(1);                
    return;
}

void Mas2DIntegratorCallback_Overflow(bool tmo, unsigned short dmas, unsigned short time_ms){
    
    // Aggiorna il risultato del massmetro: se il timeout non è un errore allora
    // viene settato il codice di successo (EXPERR_NONE) comunque!
    if(EXPOSURE_Data.expdata.options & EXPOPT_TIMEOUT_ADMITTED){
        EXPOSURE_Data.expdata.result.code = EXPERR_NONE;
    }else{
        if(tmo) EXPOSURE_Data.expdata.result.code = EXPERR_INTEGRATOR_TMO;
        else EXPOSURE_Data.expdata.result.code = EXPERR_NONE;        
    }
        
    
    // CArica i dati per l'impulso anche se non è stato eseguito (mAs == 0))
    EXPOSURE_Data.expdata.result.pulse_executed = true;
    EXPOSURE_Data.expdata.result.dmAs_pulse = dmas;
    EXPOSURE_Data.expdata.result.time_pulse_ms = time_ms;
    EXPOSURE_Data.expdata.result.dmAs_total = dmas;
    
    
    // Ferma immediatamente HVENA
    GeneratorSetHVEna(false);
    
    // Azzera HVREF: lo scambio primari non lo tocca per non sollecitarlo troppo
    GeneratorSetKvRef(0);
    
    // Spegne il segnale DET_HVON
    SetDetHvon(false);
    
    // Ferma la grigla (se in uso)
    if(EXPOSURE_Data.expdata.options & EXPOPT_USE_GRID){
         SetGridStart(false);
         SetGridUse(false);
    }
    
    // Ferma immediatamente il filamento
    FilamentSyncSet(FILAMENT_CLEAR_CURRENT);
    
    // Toglie il prep al detector (se serve) 
    if(EXPOSURE_Data.expdata.options & EXPOPT_USE_DETECTOR){
         SetDetPrep(false);
    }
    
    // Disattiva la modalità Free sullo starter 
    StarterSetFreeMode(false);
    
    
    // Fine della sequenza di esposizione
    // Se la sequenza sta aspettando la fine, il flag la fermerà 
    EXPOSURE_Data.sequence.completed_event = true;
    
    return;
}
