/*!
 * \defgroup  specificationGroup Firmware Requirements Specification
 * 
 * # Overview
 * 
 * This firmware provides functions to control the activity of the PCB-26-349 board.
 * 
 * The Board is in charge of the following operations:
 * + Control the high voltage generation, interacting with the power board: PCB/26-351;
 * + Control a mAs-meter circuit that integrate the anodic current flowing in the X-RAY tube;
 * + Control the external Anode Starter Device through a dedicated set of Input/Outputs;
 * + Control a synch digital interface to synchronize the exposure sequence with the external Detector device;
 * + Control a synch digital interface to synchronize the exposure sequence with the external Filament device;
 * 
 * The board implement a CAN based communication protocol to communicate 
 * with the MAIN CPU of the system with a Slave role.
 * 
 * # CAN BUS Communication 
 * 
 * ## Bootloader 
 * The firmware shall implement the bootloader interface integrated in the Can Bus Protocol,
 * as described in the Device Can Bus protocol specification
 * 
 * ## Communication details
 * The board shall be assigned to the following ID Addresses:
 * + Bootloader ID: 0x159;
 * + Application ID: 0x19;
 * 
 * # mAs-Meter Specification
 * 
 * ## Anodic Current Integration function
 * 
 * + The mAs meter shall integrate the anodic current signal detected by the dedicated input.
 * + The Integration shall quickly notify the complete integration event to reduce the counting error below 1%
 * + The integration shall early terminate in error if a timeout should expire.
 *  + In case of Timeout event the partial integration count shall be provided. 
 * 
 * ## mAs monitoring and fault detection
 * 
 * During the Idle time the mAs meter shall be monitored to detect possible malfunctions
 * or bad calibration status.
 * 
 * 
 * ## mAs calibration
 * The mAs-meter shall be calibrated to provide the best performances 
 *
 * ## CAN Interface Commands
 * 
 * The Firmware shall implement a set of commands a data register in the 
 * CAN protocol communication in order to:
 * 
 * + Test the mAs-meter integration performances;
 * + Monitor the mAs-meter malfunctions;
 * + Calibrate the mAs-meter.
 * 
 * # High Speed Starter Specification 
 * 
 * ## High Speed Activation
 * The Firmware shall implement functions to activated 
 * the external High Speed Starter device at the High Speed Rate.
 * 
 * The Firmware shall handle a Timeout to stop the rotation after a predefined 
 * time. The timer may be reset by the Master Software (MCPU) through interface commands (Can Bus)
 * 
 * ## Low Speed Activation
 * The Firmware shall implement functions to activated 
 * the external High Speed Starter device at low speed rate
 * 
 * The Firmware shall handle a Timeout to stop the rotation after a predefined 
 * time. The timer may be reset by the Master Software (MCPU) through interface commands (Can Bus)
 * 
 * ## Speed Rate Control
 * The Firmware shall detect the current speed level of the rotating anode
 * 
 * During any exposure sequence the exposure shall not start if the 
 * expected speed rate shouldn't be detected. 
 * 
 * ## Diagnostic Monitoring
 * The Firmware shall implement functions to handle 
 * fault conditions signaled by the High Speed Starter Device.
 * 
 * ## Service Test  
 * The Firmware shall implement functions let the Master Software (MCPU) 
 * to directly activate the Starter device with Interface command (CAN Bus)
 * for test purpose.
 * 
 * ## CAN Interface Commands
 * The Firmware shall implement command and data register to 
 * directly control the Starter device activation and its behavior.
 * 
 * # Exposure Sequences
 * 
 * ## Overview
 * The firmware shall implement the main exposure sequences
 * as follow listed:
 * + The Standard Manual 2D exposure
 * + The AEC guided 2D exposure
 * + The Standard Tomo exposure
 * + The AEC guided Tomo exposure
 * 
 * The firmware shall allow to interface with external device
 * like grid, filament and detector device to synchronize the exposure window.
 * The exposure shall perform timed or mAs oriented exposure sequences.
 * 
 * ## X-RAY activation button handling
 * The Firmware shall handle the x-ray activation button signal 
 * status to enable a valid exposure sequence.
 * 
 * @remark the x-ray activation button signal interacts directly with the electronic
 * parts of the board: if the signal should be cleared, the hardware will 
 * disable the emission. However, the firmware shall monitor its status 
 * to prevent unpredictable error generations.
 * 
 * ## High Voltage Control
 * The firmware shall interact with the hardware parts in order to provide the 
 * correct voltage reference to the closed loop high voltage driver 
 * in order to activate the correct level of the high voltage to the x-ray tube. 
 * 
 * ## External Synchronization with Detector devices
 * The Firmware shall interact with the hardware lines coming from the detector interface
 * in order to coordinate the x-ray emission with the Detector integration windows.
 * 
 * ## External Synchronization with Grid devices
 * The Firmware shall handle the hardware lines from the grid interface 
 * in order to synchronize the 2D sequences with the grid activation. 
 * 
 * ## External synchronization with Filament device
 * The Firmware should interact with the Filament device coordinating 
 * the filament current activation during the exposure preparation.
 * 
 * @remark Because the filament current cam be activated by the Master Software as well,
 * this feature shall be considered as an optional.  
 * 
 * ## Internal mAsmeter activation
 * The Firmware shall use the Internal Masmeter Integrator module
 * in order to execute exposure regulated by the mAs integration.
 * In this case, the exposure pulse shall terminate as soon as the Integrator 
 * should complete the expected counting. 
 * 
 * ## Internal Starter device control
 * The Firmware shall control the Starter Device status and, if necessary, 
 * should activate it with the internal module callbacks (Starter Module).
 * 
 * ## Exposure Manual 2D
 * 
 * The firmware shall implement the exposure 2D sequence with the kV and mAs 
 * requested by the Master Software.
 * 
 * The firmware shall control (optionally) the grid activation and the
 * should momentary disable the high voltage emission during the grid inversions.
 * 
 * The firmware shall prepare the exposure and waits (optionally) 
 * for the Detector exposure Integration window signals.
 * Due to different Detectors models allowed, the firmware should handle different
 * synchronization protocols.
 * 
 * ## Exposure AEC - 2D
 * The Firmware shall handle the sequence with the pre pulse and the main pulse 
 * generation.
 * The Pre pulse will be used by the System to determine the kV and mAs should be 
 * used in the pulse for the right exposure.
 * 
 * As in the case of Manual 2D, the firmware shall 
 * synchronize the emission of both pulses with the detector and grid signals.
 * 
 * ## Exposure Tomo Manual Sequence
 * 
 * The firmware shall handle the Tomography exposure sequence: 
 * a predefined number of pulses will be generated in synchro with the Detector
 * device. The synchronization method can be Detector guided or internally guided 
 * depending by the Detector model used.  
 * 
 * The Firmware shall Integrate the requested mAs for every pulse
 * of the sequence.
 * 
 * In the case of the Tomography  sequence the grid device shall never be used.
 *  
 * ## Exposure AEC - Tomo
 * 
 * The Firmware shall implement a Tomography exposure with the pre pulse.
 * The pre pulse shall be used by the System to determine the correct kV and mAs to 
 * be used for the Tomography pulses.
 * 
 * As in the Manual Tomography, the grid device shall never be used.
 * 
 * ## Diagnostic
 * 
 * The Firmware shall monitor the hardware signals during the emission and the preparation
 * to early terminate the emission in case of malfunctions:
 * + The effective kV level;
 * + The effective anodic current;
 * + The effective value of the Generator Power Supply;
 * + The exposure time length
 * 
 *
 * ## CAN Bus Interface
 * 
 * The Exposure mode, options, parameters (inputs and ouputs), 
 * shall be exchanged through command and registers of the 
 * Can Bus protocol.  
 * 
 * 
 */

/*!
 * \defgroup  descriptionGroup Firmware Requirements Description
 * 
 */

/*!
 * \defgroup  implementationGroup Firmware Module Implementation
 * 
 */


/*!
 * \mainpage
 *
 * # Overview
 *
 * This Firmware implements the functions of the PCB/25-349 following the 
 * firmware requirement specifications.
 * 
 * + \ref specificationGroup
 * + \ref descriptionGroup
 * + \ref implementationGroup
 * 
 */



#ifndef _APPLICATION_H    /* Guard against multiple inclusion */
#define _APPLICATION_H

// Defines the Application revision code

/** \addtogroup applicationConstants
 *  @{
*/

// Application Revision 
static const unsigned char  APPLICATION_MAJ_REV =  1 ;  //!< Revision Major Number
static const unsigned char  APPLICATION_MIN_REV =  0 ;  //!< Revision Minor Number
static const unsigned char  APPLICATION_SUB_REV =  1 ;  //!< Revision build Number

/** @}*/
//___________________ SELEZIONE MODULI _____________________
#define CAN_BUS_ACTIVATION

//___________________ SELEZIONE FUNZIONAMENTO _____________________
//#define TEST_SWITCH
//#define TEST_REFERENCE 
#define RUN_CONST_CURRENT   // Corrente Fissa
//#define RUN_CONST_VOLTAGE // Regolazione tensione di uscita

#define MOSFET_SWITCH_ENABLED // Attivazione Switching Mosfets

//___________________ SELEZIONE FASE _____________________
//#define GET_FASE_FROM_VAC
#define GET_FASE_FROM_SIN
//#define GET_FASE_FROM_CONST 1

//___________________ IMPOSTAZIONE DAC _____________________
#define SENS_VREF 2.5       // Volt
#define SENS_ISENSE 100     // mV/A
#define DAC_REFERENCE 3.3   // Impostazione uC-DAC

#define MAX_SENS_CURRENT (SENS_VREF*1000/SENS_ISENSE)
#define DAC(I) (unsigned short) (I * SENS_ISENSE * 65.535 / DAC_REFERENCE)
 
//___________________ PERFORMANCES _____________________
#define VAC_INPUT (220*1.4)    
#define VAC_THRESHOLD 5

#define AC_SMP_TIME_us 120
#define AC_FREQ 50
#define SIN_CORRECT_FASE_us 650

// target di tensione e corrente
#define TARGET_VOLTAGE 560
#define MAX_CURRENT 20

#define MIN_VACIN (VAC_INPUT*0.7)
#define ALARM_VAC_TMO 200 // 15ms unit alarm vac reset time
#endif 