#!/usr/bin/env python
# -*- coding: utf-8 -*-
import rospy
import time
from sensor_msgs.msg import Imu
from kobuki_msgs.msg import MotorPower # Nécessaire pour le Turtlebot2


class ReactiveController:
    def __init__(self):
        rospy.init_node('reactive_process')
        
        # Seuil de détection de choc
        self.threshold = 0.3 
        
        # Subscriber pour l'IMU
        self.sub_imu = rospy.Subscriber('/mobile_base/sensors/imu_data', Imu, self.imu_callback)
        
        # Publisher pour couper les moteurs
        self.pub_motor = rospy.Publisher('/mobile_base/commands/motor_power', MotorPower, queue_size=10)
        
        rospy.loginfo("Noeud Reactif Initialisé")

    def imu_callback(self, data):

        if self.detect_collision(data):
	    print("COLLISION DÉTECTÉE ! Arrêt des moteurs.")
            msg = MotorPower()
            msg.state = MotorPower.OFF
            self.pub_motor.publish(msg)

    def detect_collision(self, imu_msg):
	# On recupere les accélérations
        ax = imu_msg.linear_acceleration.x
	ay = imu_msg.linear_acceleration.y
	az = imu_msg.linear_acceleration.z

	gravity = 9.81
	total_accel = (ax**2 + ay**2 + az**2)**0.5
	
	# si l'acceleration est trop forte on concidere qu'il y a colision
	if abs(total_accel - gravity) > self.threshold:
		return True 
        return False

if __name__ == '__main__':
    try:
        node = ReactiveController()
        rospy.spin()
    except rospy.ROSInterruptException:
        pass
