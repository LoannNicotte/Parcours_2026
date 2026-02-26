#!/usr/bin/env python
# -*- coding: utf-8 -*-
import rospy
import numpy as np
import tty
import sys
import select
import termios
from geometry_msgs.msg import Twist

# Definition of classs
class Teleoperation_Node:
    def __init__(self, node_name):
        # Initialisation du neoud ROS
        rospy.init_node(node_name)

        # Récupération des touches depuis le serveur de paramètres (ou valeurs par défaut)
        self.k_fwd = rospy.get_param('~key_fwd', 't')
        self.k_bwd = rospy.get_param('~key_bwd', 'b')
        self.k_right = rospy.get_param('~key_right', 'h')
        self.k_left = rospy.get_param('~key_left', 'f')
        self.k_fwd_l = rospy.get_param('~key_fwd_l', 'r')
        self.k_fwd_r = rospy.get_param('~key_fwd_r', 'y')
        self.k_bwd_l = rospy.get_param('~key_bwd_l', 'v')
        self.k_bwd_r = rospy.get_param('~key_bwd_r', 'n')
        self.k_inc = rospy.get_param('~key_inc', 'a')
        self.k_dec = rospy.get_param('~key_dec', 'q')
        self.k_stop = rospy.get_param('~key_stop', 'g')

        # Topic de commande pour TurtleBot2 dans Gazebo 
        self.topic_name = '/cmd_vel_mux/input/navi'
        self.pub = rospy.Publisher(self.topic_name, Twist, queue_size=10)

        # Initialisation des vitesses
        self.lin_vel = 0.2  # m/s
        self.ang_vel = 0.5 # rad/s
        
        self.run()

    def getKey(self):
        settings = termios.tcgetattr(sys.stdin)
        tty.setraw(sys.stdin.fileno())
        key = sys.stdin.read(1)
        termios.tcsetattr(sys.stdin, termios.TCSADRAIN, settings)
        return key

    def run(self):
        while not rospy.is_shutdown():
            key = self.getKey()
            msg = Twist()

            # Mouvements simples
            if key == self.k_fwd:
                msg.linear.x = self.lin_vel
            elif key == self.k_bwd:
                msg.linear.x = -self.lin_vel
            elif key == self.k_left:
                msg.angular.z = self.ang_vel
            elif key == self.k_right:
                msg.angular.z = -self.ang_vel

            # Virages combinés (Forward/Backward + Turn)
            elif key == self.k_fwd_l:
                msg.linear.x = self.lin_vel
                msg.angular.z = self.ang_vel
            elif key == self.k_fwd_r:
                msg.linear.x = self.lin_vel
                msg.angular.z = -self.ang_vel
            elif key == self.k_bwd_l:
                msg.linear.x = -self.lin_vel
                msg.angular.z = -self.ang_vel
            elif key == self.k_bwd_r:
                msg.linear.x = -self.lin_vel
                msg.angular.z = self.ang_vel

            # Gestion vitesse (+/- 10%)
            elif key == self.k_inc:
                self.lin_vel *= 1.1
                self.ang_vel *= 1.1
                print("Vitesse augmentée de 10%")
            elif key == self.k_dec:
                self.lin_vel *= 0.9
                self.ang_vel *= 0.9
                print("Vitesse diminuée de 10%")

            # Arrêt
            elif key == self.k_stop:
                msg.linear.x = 0
                msg.angular.z = 0
                print("STOP")

            elif key == '\x03': # Ctrl+C
                break

            self.pub.publish(msg)

if __name__ == '__main__':
    try:
        Teleoperation_Node('my_teleoperation_node')
    except rospy.ROSInterruptException:
        pass
