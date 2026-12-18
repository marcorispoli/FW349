#define _PROTOCOL_C

#include "application.h"
#include "protocol.h"
#include "../masmeter/mas.h"
#include "../starter/starter.h"
#include "../exposure/exposure.h"


static void ApplicationProtocolCommandHandler(uint8_t cmd, uint8_t d0,uint8_t d1,uint8_t d2,uint8_t d3 ); //!< This is the Command protocol callback
static volatile unsigned char current_command = 0;

/**
 * This function initializes the CAN Protocol module.
 * 
 * The function calls the library API  MET_Can_Protocol_Init() in order to:
 * + Set the Device Identifier;
 * + The number of implemented STATUS registers;
 * + The number of implemented DATA registers;
 * + The number of implemented PARAMETER registers;
 * + The Application revision 
 * + The protocol command handler;
 * 
 * The function initializes the Parameters with the default value   
 * with the library MET_Can_Protocol_SetDefaultParameter() function.
 * 
 */
void ApplicationProtocolInit ( void )
{
     
    // Initialize the Met Can Library
    MET_Can_Protocol_Init(MET_CAN_APP_DEVICE_ID, MET_CAN_STATUS_REGISTERS, MET_CAN_DATA_REGISTERS, MET_CAN_PARAM_REGISTERS, APPLICATION_MAJ_REV, APPLICATION_MIN_REV, APPLICATION_SUB_REV, ApplicationProtocolCommandHandler);
    
  
    
}
  
/**
 * This function shall be called by the MAIN loop application 
 * in order to manage the reception/transmission protocol activities.
 * 
 * The function merely call the library function  MET_Can_Protocol_Loop().
 */
void inline ApplicationProtocolLoop(void){
    
    // Handles the transmission/reception protocol
    MET_Can_Protocol_Loop();        
    
}




/**
* \ingroup mAsmeterCanInterface
* 
* Command ID: CMD_MAS_AUTO_CALIBRATION (see \ref PROTOCOL_COMMANDS_t)
* 
* This command executes the MasAutoCalibration() routine,
* starting the Auto Calibration procedure. 
* See the Auto Calibration function description.
* 
* @param
* + no parameters needed         
*  
* @return 
* + IMMEDIATE EXECUTED(0,0) Auto Calibration Started 
* + IMMEDIATE ERROR(MET_CAN_COMMAND_NOT_ENABLED) if cannot be executed
* 
*/
void _CMD_MAS_AUTO_CALIBRATION(void){
    if(MasAutoCalibration()) MET_Can_Protocol_returnCommandExecuted(0,0);
    else MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
    return;
}

/**
* \ingroup mAsmeterCanInterface
* 
* Command ID: CMD_MAS_MANUAL_CALIBRATION (see \ref PROTOCOL_COMMANDS_t)
* 
* This command executes the MasManualCalibration() routine,
* starting the Manual Calibration procedure. 
* See the Manual Calibration section for details. 
* 
* @note The command returns an immediate execution code. 
* The Master shall monitor command execution monitoring the 
* "SystemStatusRegister.mas_manual_calibration_activated" flag:
* + This flag is activated as soon as the calibration starts;
* + This flag is cleared as soon as the calibration terminates and the 
* calibrated data are stored into the \ref MasParamRegister.
* 
*          
* @param
* + d0: this is the anodic current in mA used for calibration.
* 
* @return 
* + SUCCESS: MET_Can_Protocol_returnCommandExecuted(0,0);
* + ERROR: MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
* 
* 
*/
void _CMD_MAS_MANUAL_CALIBRATION(uint8_t d0){
    
    if(MasManualCalibration(d0)) MET_Can_Protocol_returnCommandExecuted(0,0);
    else MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
    return;
}

/**
* \ingroup mAsmeterCanInterface
* 
* Command ID: CMD_MAS_START_INTEGRATOR (see \ref PROTOCOL_COMMANDS_t)
* 
* This command executes the StartIntegrator() routine, starting external Integrator function.
*
* At the Integration completion, the resulting data will be available in the \ref MasIntegratorStatusRegister Status Register.
* 
* This command accepts two composed parameters:
* + dMas = d0 + 256 * d1. This is the mAs in 0.1 units (10 equals 1 mAs).
* + Integrator Timeout (ms) = d2 + 256 * d3;
*
* @param
* 
* + d0: dmas low byte;
* + d1: dmas high byte;
* + d2: timeout low byte;
* + d3: timeout high byte;
* 
* @return
* 
* + SUCCESS: MET_Can_Protocol_returnCommandExecuted(0,0);
* + ERROR: MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
*/
void _CMD_MAS_START_INTEGRATOR(uint8_t d0,uint8_t d1,uint8_t d2,uint8_t d3){
    
   if(StartIntegrator(((unsigned short) d0 + 256* (unsigned short) d1), ((unsigned short) d2 + 256 * (unsigned short) d3), 0)) MET_Can_Protocol_returnCommandExecuted(0,0);
   else MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
   return;
}
                
/**
* \ingroup StarterCanInterface
* 
* Command ID: CMD_STARTER (see \ref PROTOCOL_COMMANDS_t)
* 
* This command executes commands on the High Speed Starter device.
* The command accepts one parameter:
* + Command Code = d0;
* 
* Command Code Options (see \ref CMD_STARTER_CODES_t):
* + CMD_STARTER_STOP: STOP ROTATING. The High Speed Switch Off the anode rotation.
* + CMD_STARTER_HS_MODE: START HIGH SPEED MODE. The Starter executes an High Speed Activation.
* + CMD_STARTER_LS_MODE: START LOW SPEED MODE. The Starter executes a Low Speed Activation.
* + CMD_STARTER_RST_TMO: RESET TIMEOUT. The activation timeout is reset to 0
* + CMD_STARTER_RST_FAULT: RESET FAULT CONDITION. In case of an active fault this command try to reset it.
*
* @warning in case of an active fault condition, only the RESET FAULT command is processed.
* 
* @param d0: command code
* 
* @return
* 
* + SUCCESS: MET_Can_Protocol_returnCommandExecuted(0,0);
* + ERROR: MET_CAN_COMMAND_NOT_ENABLED in case of disabled condition (fault).
* + ERROR: MET_CAN_COMMAND_BUSY in case of command pending.
*/
void _CMD_STARTER(uint8_t d0){
   int retcode = 0;
    
   switch(d0){
       case CMD_STARTER_STOP: // Stop rotation command
           if(StarterStop()) MET_Can_Protocol_returnCommandExecuted(0,0);
           else MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_BUSY);
           break;
       case CMD_STARTER_HS_MODE:
           retcode = StarterActivateHsRun();
           if(retcode == 0)  MET_Can_Protocol_returnCommandExecuted(0,0);
           else if(retcode == -1)  MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
           else if(retcode == -2)  MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_BUSY);
           else MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
           break;
        case CMD_STARTER_LS_MODE:
           retcode = StarterActivateLsRun();
           if(retcode == 0)  MET_Can_Protocol_returnCommandExecuted(0,0);
           else if(retcode == -1)  MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
           else if(retcode == -2)  MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_BUSY);
           else MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
           break;
        case CMD_STARTER_RST_TMO:
           StarterResetTimeout();
           MET_Can_Protocol_returnCommandExecuted(0,0);           
           break;
        case CMD_STARTER_RST_FAULT:
           if(StarterResetFault()) MET_Can_Protocol_returnCommandExecuted(0,0);
           else MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_BUSY);                   
           break;
   } 
 
   return;
}


/**
* \ingroup ExposureCanInterface
* 
* Command ID: CMD_EXPOSURE_GEN_DATA (see \ref PROTOCOL_COMMANDS_t)
* 
* This command uploads the Generator related data for a given exposure pulse in a sequence.
* 
* The Exposure sequence can be made with three different pulse types:
* + A Pre exposure pulse (called pre): this is the first pulse used in an AEC sequence (2D o 3D);
* + A Main Pulse (called Pulse): this is a Main pulse in a Manual or AEC 2D sequence.
* + A Tomo Pulse (called Tomo Pulse): this is a Main pulse in a Manual or AEC 3D sequence.
*  
* The Parameter d0 defines the target pulse:
* |D0|TARGET PULSE|
* |:--:|:--:|
* |0|PRE PULSE|   
* |1|MAIN PULSE|
* |2|TOMO PULSE|
* 
* The Parameter D1 and D2 defines the requested kV in 100V units, called dKv (200 dKv = 20.0kV) 
* + Target dkV = (D1 + 256 * D2)
* 
* @remark The valid target kV is in the range of 20 to 49 kV ([d2:d1] in the range of 200:490 )
* @warning the command is rejected in the case of an invalid kV parameter
* 
* The Parameter D3 defines the generator features: to be implemented
* 
* @param d0: Target Pulse Code
* @param d1: dkV low byte 
* @param d2: dkV high byte
* @param d3: Options
* 
* @return
* 
* + SUCCESS: MET_Can_Protocol_returnCommandExecuted(0,0);
* + ERROR: MET_CAN_COMMAND_INVALID_DATA
* 
*/
void _CMD_EXPOSURE_GEN_DATA(uint8_t d0,uint8_t d1,uint8_t d2,uint8_t d3){
   
   // Il caricamento dei dati è consentito solo se il segnale XRAY REQUEST 
   // (pulsante raggi) è attivo.
   if(!GetXrayRequest()){
        MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
        return;
   }
   
   // Controllo sull'entità dei kV
   unsigned short dkv = ((unsigned short) d1 + 256 * (unsigned short) d2);
   if( (dkv<200) || (dkv>490)) {
       MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_INVALID_DATA);
        return;
   }
   
   // Sulla base dei kV selezionati e delle options (non implementate) 
   // dsi determina l'impostazione dell oscambio dei primari ottimale.
   // Per ora si utilizza la sequenza usata per Z175, poi si vedrà
   /*
            SW1(a)   SW2(b)
    *   25    1        0
    *   26    0        1
    *   44    0        0
    * 
    */
   bool sw1;
   bool sw2;
   if(dkv < 260){
       sw1 = true;
       sw2 = false;
   }else if(dkv < 440){
       sw1 = false;
       sw2 = true;
   }else{
       sw1 = false;
       sw2 = false;
   }
   
   _EXPOSURE_PULSE_TYPE_t pulse = (_EXPOSURE_PULSE_TYPE_t) d0;
   if(pulse == EXPOSURE_PRE_PULSE){
       // Dati pre impulso
       EXPOSURE_Data.expdata.pre_pulse.generator.validated = true;       
       EXPOSURE_Data.expdata.pre_pulse.generator.dkv = dkv;
       EXPOSURE_Data.expdata.pre_pulse.generator.sw1 = sw1;
       EXPOSURE_Data.expdata.pre_pulse.generator.sw2 = sw2;
   }else if(pulse == EXPOSURE_MAIN_PULSE){
       // Dati impulso 2D
       EXPOSURE_Data.expdata.main_pulse.generator.validated = true;       
       EXPOSURE_Data.expdata.main_pulse.generator.dkv = dkv;
       EXPOSURE_Data.expdata.main_pulse.generator.sw1 = sw1;
       EXPOSURE_Data.expdata.main_pulse.generator.sw2 = sw2;
   }else if(pulse == EXPOSURE_TOMO_PULSE){
       // Dati impulso Tomo
       EXPOSURE_Data.expdata.tomo_pulse.generator.validated = true;       
       EXPOSURE_Data.expdata.tomo_pulse.generator.dkv = dkv;
       EXPOSURE_Data.expdata.tomo_pulse.generator.sw1 = sw1;
       EXPOSURE_Data.expdata.tomo_pulse.generator.sw2 = sw2;
   }
   
   
   MET_Can_Protocol_returnCommandExecuted(0,0);
   return;
}

/**
* \ingroup ExposureCanInterface
* 
* Command ID: CMD_EXPOSURE_MAS_DATA (see \ref PROTOCOL_COMMANDS_t)
* 
* This command uploads the Integrator related data for a given exposure pulse in a sequence.
* 
* The Exposure sequence can be made with three different pulse types:
* + A Pre exposure pulse (called pre): this is the first pulse used in an AEC sequence (2D o 3D);
* + A Main Pulse (called Pulse): this is a Main pulse in a Manual or AEC 2D sequence.
* + A Tomo Pulse (called Tomo Pulse): this is a Main pulse in a Manual or AEC 3D sequence.
*  
* The Parameter d0 defines the target pulse:
* |D0|TARGET PULSE|
* |:--:|:--:|
* |0|PRE PULSE|   
* |1|MAIN PULSE|
* |2|TOMO PULSE|
* 
* The Parameter D1 and D2 defines the requested mAs in 0.1 mAs units (called dmAs: 200 dmAs = 20 mAs) 
* + Target dmAs = (D1 + 256 * D2)
* 
* @remark The valid target mAs is in the range of 0.1 to 640 mAs ([d2:d1] in the range of 1:6400 )
* @warning the command is rejected in the case of an invalid mAs parameter
* 
* The Parameter D3 defines the exposure Timeout expressed in 0.1 seconds/unit 
* + The maximum timeout for a pulse hence is 25.5 seconds
* 
 * 
 * @param d0: Target Pulse Code
 * @param d1: dmAs low byte 
 * @param d2: dmAs high byte
 * @param d3: Timeout (100ms unit)
 * 
 * @return
 * 
 * + SUCCESS: MET_Can_Protocol_returnCommandExecuted(0,0);
 * + ERROR: MET_CAN_COMMAND_INVALID_DATA
 */
void _CMD_EXPOSURE_MAS_DATA(uint8_t d0,uint8_t d1,uint8_t d2,uint8_t d3){
   // Il caricamento dei dati è consentito solo se il segnale XRAY REQUEST 
   // (pulsante raggi) è attivo.
   if(!GetXrayRequest()){
        MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
        return;
   }
   
   // Controllo sull'entità dei mAs
   unsigned short dmas = ((unsigned short) d1 + 256 * (unsigned short) d2);
   if(dmas>6400) {
       MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_INVALID_DATA);
       return;
   }
   _EXPOSURE_PULSE_TYPE_t pulse = (_EXPOSURE_PULSE_TYPE_t) d0;
   
   if(pulse == EXPOSURE_PRE_PULSE){
       // Dati pre impulso
       EXPOSURE_Data.expdata.pre_pulse.integrator.validated = true;       
       EXPOSURE_Data.expdata.pre_pulse.integrator.dmas = dmas;
       EXPOSURE_Data.expdata.pre_pulse.integrator.tmo_ms = d3 * 100;
   }else if(pulse == EXPOSURE_MAIN_PULSE){
       // Dati impulso 2D
       EXPOSURE_Data.expdata.main_pulse.integrator.validated = true;       
       EXPOSURE_Data.expdata.main_pulse.integrator.dmas = dmas;
       EXPOSURE_Data.expdata.main_pulse.integrator.tmo_ms = d3 * 100;
   }else if(pulse == EXPOSURE_TOMO_PULSE){
       // Dati impulso Tomo
       EXPOSURE_Data.expdata.tomo_pulse.integrator.validated = true;       
       EXPOSURE_Data.expdata.tomo_pulse.integrator.dmas = dmas;
       EXPOSURE_Data.expdata.tomo_pulse.integrator.tmo_ms = d3 * 100;
   }
   
   
   MET_Can_Protocol_returnCommandExecuted(0,0);
   return;
}

/**
* \ingroup ExposureCanInterface
* 
* Command ID: CMD_EXPOSURE_START (see \ref PROTOCOL_COMMANDS_t)
* 
* This command starts an exposure sequence. 
* 
*  
* The Parameter d0 defines the exposure sequence mode:
* |D0|EXPOSURE MODE|
* |:--:|:--:|
* |0|MANUAL 2D EXPOSURE|   
* |1|AEC 2D EXPOSURE|
* |2|MANUAL TOMO EXPOSURE|
* |3|TOMO WITH AEC EXPOSURE|
* 
* The Parameter D1 defines the Options of the exposure (see \ref _EXPOSURE_OPTIONS_t)
* The Options are Bit Fields OR conditions where each bnit enable/disable/set a given option
* as described by the following table: 
* |D1-BIT|OPTION NAME|DESCRIPTION|
* |:--:|:--:|:--:|
* |B0|EXPOPT_USE_GRID|The Exposure requires the Grid device synch signals|   
* |B1|EXPOPT_USE_DETECTOR|The Exposure requires the Detector device synch signals|   
* |B2|EXPOPT_USE_HS_STARTER|The Exposure requires the High Speed rotation (*)|   
* |B3|EXPOPT_USE_FILAMENT_SYNC|The Exposure requires the Filament Synch signals|
* |B3|EXPOPT_TIMEOUT_ADMITTED|The Exposure admits the Integrator Timeout as a valid exposure termination|   
* 
* @note (*) If the High Speed option is cleared, the Low Speed is used instead.
* @remark If the High Speed Rotation is already running, the Low Speed option is ignored.
* 
* @remark The Procedure can Start only if the Generator and Integrator data are present!
*  
* 
* @param d0: Exposure Mode
* @param d1: Exposure Options
* 
* @return
* 
* + SUCCESS: MET_Can_Protocol_returnCommandExecuting();
* + ERROR: MET_CAN_COMMAND_INVALID_DATA
*/
void _CMD_EXPOSURE_START(uint8_t d0,uint8_t d1){
   // Il caricamento dei dati è consentito solo se il segnale XRAY REQUEST 
   // (pulsante raggi) è attivo.
   if(!GetXrayRequest()){
        MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_ENABLED);
        return;
   }
  
   // Definizione dei parametri
  _EXPOSURE_MODE_t exposure_mode = (_EXPOSURE_MODE_t) d0;
  if(exposure_mode >= EXPOSURE_INVALID){
      MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_INVALID_DATA);
      return;
  }
  
  _EXPOSURE_OPTIONS_t exposure_options = (_EXPOSURE_OPTIONS_t) d1;
   
  EXPOSURE_Data.expdata.mode = exposure_mode;
  EXPOSURE_Data.expdata.options = exposure_options;
  
  if(ExposureStart()) MET_Can_Protocol_returnCommandExecuting();
  else MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_INVALID_DATA);
  
  return;
}


/**
 * This is the Command Handler implementation
 *  
 */
void ApplicationProtocolCommandHandler(uint8_t cmd, uint8_t d0,uint8_t d1,uint8_t d2,uint8_t d3 ){
    switch(cmd){
        case MET_COMMAND_ABORT: MET_Can_Protocol_returnCommandAborted(); break;
        case CMD_MAS_AUTO_CALIBRATION: _CMD_MAS_AUTO_CALIBRATION(); break;            
        case CMD_MAS_MANUAL_CALIBRATION:_CMD_MAS_MANUAL_CALIBRATION(d0); break;
        case CMD_MAS_START_INTEGRATOR: _CMD_MAS_START_INTEGRATOR(d0,d1,d2,d3); break;
        case CMD_STARTER:_CMD_STARTER(d0); break;
        
        case CMD_EXPOSURE_GEN_DATA: _CMD_EXPOSURE_GEN_DATA(d0,d1,d2,d3); break;
        case CMD_EXPOSURE_MAS_DATA: _CMD_EXPOSURE_MAS_DATA(d0,d1,d2,d3); break;
        case CMD_EXPOSURE_START: _CMD_EXPOSURE_START(d0,d1); break;
        
        default:MET_Can_Protocol_returnCommandError(MET_CAN_COMMAND_NOT_AVAILABLE);
    }
    return;
}

/*
 
 CMD_EXPOSURE_GEN_DATA=5,       //!< UPLOAD THE GENERATOR DATA FOR THE EXPOSURE 
   CMD_EXPOSURE_MAS_DATA=6,       //!< UPLOAD THE INTEGRATION DATA FOR THE EXPOSURE 
   CMD_EXPOSURE_START=7,          //!< ACTIVATE THE EXPOSURE SEQUENCE WITH THE MODE AND OPTIONS
 
 */

/**
 * This function assign a status register data to the STATUS REGISTERS of the CAN BUS
 * 
 * #Usage
 * + Define a register structure initialized with the IDX of the STATUS register index;
 * + Set properly the content of the register.
 * + Call the function:  encodeStatusRegister(&TargetRegister). This call insert the Target register 
 * content into the CAN STATUS register at the proper IDX.
 * 
 * 
 * @param reg: this is the register structure to be filled with the STATUS register
 */
void encodeStatusRegister(void* reg){
    MET_Can_Protocol_SetStatusReg(((REGISTER_STRUCT_t*) reg)->idx, 0, ((REGISTER_STRUCT_t*) reg)->d0 );
    MET_Can_Protocol_SetStatusReg(((REGISTER_STRUCT_t*) reg)->idx, 1, ((REGISTER_STRUCT_t*) reg)->d1 );
    MET_Can_Protocol_SetStatusReg(((REGISTER_STRUCT_t*) reg)->idx, 2, ((REGISTER_STRUCT_t*) reg)->d2 );
    MET_Can_Protocol_SetStatusReg(((REGISTER_STRUCT_t*) reg)->idx, 3, ((REGISTER_STRUCT_t*) reg)->d3 );
}

/**
 * This function provides the CAN DATA Register content.
 * 
 * #Usage
 * + Define a register structure initialized with the IDX of the DATA register index;
 * + Call the function:  decodeDataRegister(&TargetRegister);
 * + Use the TargetRegister.fields as needed.
 * 
 * NOTE: the DATA register is a read only register which data content 
 * is set by the remote MASTER application.
 * 
 * @param reg: this is the register structure to be filled with the DATA register
 */
void decodeDataRegister(void* reg){
     int register_offset = ((REGISTER_STRUCT_t*) reg)->idx;
   
    ((REGISTER_STRUCT_t*) reg)->d0 = MET_Can_Protocol_GetData(register_offset, 0);
    ((REGISTER_STRUCT_t*) reg)->d1 = MET_Can_Protocol_GetData(register_offset, 1);
    ((REGISTER_STRUCT_t*) reg)->d2 = MET_Can_Protocol_GetData(register_offset, 2);
    ((REGISTER_STRUCT_t*) reg)->d3 = MET_Can_Protocol_GetData(register_offset, 3);
    return;
}

/**
 * This function provides the CAN PARAM Register content.
 * 
 * #Usage
 * + Define a register structure initialized with the IDX of the target PARAM register index;
 * + Call the function:  decodeParamRegister(&TargetRegister);
 * + Use the TargetRegister.fields as needed.
 * 
 * NOTE: the PARAM register is a read only register which data content 
 * is set by the remote MASTER application.
 * 
 * @param reg: this is the register structure to be filled with the PARAM register.
 */
void decodeParamRegister(void* reg){
    
    // Read the idx from the reg structure. It shall be initialized with the target IDX
    int register_offset = ((REGISTER_STRUCT_t*) reg)->idx;
     
    ((REGISTER_STRUCT_t*) reg)->d0 = MET_Can_Protocol_GetParameter(register_offset, 0);
    ((REGISTER_STRUCT_t*) reg)->d1 = MET_Can_Protocol_GetParameter(register_offset, 1);
    ((REGISTER_STRUCT_t*) reg)->d2 = MET_Can_Protocol_GetParameter(register_offset, 2);
    ((REGISTER_STRUCT_t*) reg)->d3 = MET_Can_Protocol_GetParameter(register_offset, 3);
    return;
   
}

/**
 * This function assign a param register content to the PARAM REGISTER Array of the CAN BUS
 * 
 * #Usage
 * + Define a register structure initialized with the IDX of the STATUS register index;
 * + Set properly the content of the register.
 * + Call the function:  encodeParamRegister(&TargetRegister). This call insert the Target register 
 * content into the CAN PARAM register at the proper IDX.
 * 
 * 
 * @param reg: this is the register structure to be filled with the PARAM register
 */
void encodeParamRegister(void* reg){
    MET_Can_Protocol_SetParameter(((REGISTER_STRUCT_t*) reg)->idx, 0, ((REGISTER_STRUCT_t*) reg)->d0 );
    MET_Can_Protocol_SetParameter(((REGISTER_STRUCT_t*) reg)->idx, 1, ((REGISTER_STRUCT_t*) reg)->d1 );
    MET_Can_Protocol_SetParameter(((REGISTER_STRUCT_t*) reg)->idx, 2, ((REGISTER_STRUCT_t*) reg)->d2 );
    MET_Can_Protocol_SetParameter(((REGISTER_STRUCT_t*) reg)->idx, 3, ((REGISTER_STRUCT_t*) reg)->d3 );
}