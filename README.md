# Pafik RC car #

This a repository of project realizing a pretty bold idea of making semi-automotive RC car named "Pafik". 


The general initial assumption is to allow the vehicle to work in two separate modes:
- *MANUAL* - when Pafik is being steered using dedicated attachment to client's laptop;
  this is mode is based on radio comunication between two Arduino boards: one in the 'attachment' and another in vehicle, which will be responsible for physical layer managment of Pafik (motors, servos)
- *AUTO* - when car is under controll of decision layer located at Raspberry Pi 5 board; this board will combine tasks of sensor data interpreting and testing decision-making algorithms including these based on simple AI models and lidar data

## LOGBOOK ##
*18.08.2026* - official start, estabilishing GitHub repo
*24.09.2026* - estabilishing basic radio link & pushing some testing code
*29.09.2026* - switching from Arduino IDE to Platform IO in VS Code, reorganisation
*05.10.2026* - initial sketch of arbitrage algorithm in ground station steering 
*06.10.2026* - first unit tests
*08.10.2026* - separating logical & physical layer; creating a logging system
*19.10.2026* - initial sketch of onboard controller code
*21.10.2026* - working setup-pinging & logging
*27.10.2026* - initial test of remote logging on lcd via shift register

