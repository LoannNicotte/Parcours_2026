#!/usr/bin/env python
import rospy
import numpy as np
import tty
import sys
import select
import termios
from geometry_msgs.msg import Twist

# Definition of class
class Teleoperation_Node:
    def __init__(self, node_name):
        # Initialisation du noeud ROS
        rospy.init_node(node_name)

        # Récupération des touches depuis le serveur de paramètres (ou valeurs par défaut)
        self.key_forward = rospy.get_param('~key_forward', 'u')
        self.key_backward = rospy.get_param('~key_backward', 'j')
        self.key_left = rospy.get_param('~key_left', 'h')
        self.key_right = rospy.get_param('~key_right', 'k')
        self.key_inc = rospy.get_param('~key_inc', 'f')
        self.key_dec = rospy.get_param('~key_dec', 's')

        # Topic de commande pour TurtleBot2 dans Gazebo 
        self.topic_name = '/cmd_vel_mux/input/navi'
        self.pub = rospy.Publisher(self.topic_name, Twist, queue_size=10)

        # Initialisation des vitesses
        self.linear_speed = 0.2  # m/s
        self.angular_speed = 0.5 # rad/s
        
        self.run()

    def getKey(self):
        settings = termios.tcgetattr(sys.stdin)
        tty.setraw(sys.stdin.fileno())
        key = sys.stdin.read(1)
        termios.tcsetattr(sys.stdin, termios.TCSADRAIN, settings)
        return key

    def run(self):
        print("Commandes : {} (av), {} (ar), {} (g), {} (d)".format(
            self.key_forward, self.key_backward, self.key_left, self.key_right))
        print("Vitesse : {} (+10%), {} (-10%) | Ctrl+C pour quitter".format(
            self.key_inc, self.key_dec))

        while not rospy.is_shutdown():
            key = self.getKey()
            msg = Twist()

            if key == self.key_forward:
                msg.linear.x = self.linear_speed
            elif key == self.key_backward:
                msg.linear.x = -self.linear_speed
            elif key == self.key_left:
                msg.angular.z = self.angular_speed
            elif key == self.key_right:
                msg.angular.z = -self.angular_speed
            elif key == self.key_inc:
                self.linear_speed *= 1.1
                self.angular_speed *= 1.1
                print("Vitesse augmentée : Lin={:.2f}, Ang={:.2f}".format(self.linear_speed, self.angular_speed))
            elif key == self.key_dec:
                self.linear_speed *= 0.9
                self.angular_speed *= 0.9
                print("Vitesse diminuée : Lin={:.2f}, Ang={:.2f}".format(self.linear_speed, self.angular_speed))
            elif key == '\x03': # Ctrl+C
                break

            self.pub.publish(msg)

if __name__ == '__main__':
    try:
        Teleoperation_Node('my_teleoperation_node')
    except rospy.ROSInterruptException:
        pass