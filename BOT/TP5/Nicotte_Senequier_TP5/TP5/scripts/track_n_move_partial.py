#!/usr/bin/env python
# -*- coding: utf-8 -*-

import rospy
import sys
import cv2
import select
import tty
import termios
import message_filters
import numpy as np
from sensor_msgs.msg import Image
from geometry_msgs.msg import Twist
from cv_bridge import CvBridge, CvBridgeError

"""
Hints:
    Aruco markers:
        https://mecaruco2.readthedocs.io/en/latest/notebooks_rst/Aruco/Aruco.html
    Histogram Backprojection
        https://docs.opencv.org/3.4/dc/df6/tutorial_py_histogram_backprojection.html
    Meanshift & Camshift:
        https://opencv-python-tutroals.readthedocs.io/en/latest/py_tutorials/py_video/py_meanshift/py_meanshift.html
"""

class Node:

    def __init__(self, type_):
        """
        Initialization of aproximated synchronized subscription to topics.
        """
        self.mode = type_
	self.searching = False
	self.search_start_time = 0
	self.search_duration = 6.28 / 0.5 # time for 360° at 0.5 rad/s
	self.settings = termios.tcgetattr(sys.stdin)

        rospy.init_node('track_n_move')
        # Topic subscription
        rgb_sub = message_filters.Subscriber('/camera/rgb/image_raw', Image)
        depth_sub = message_filters.Subscriber('/camera/depth/image_raw', Image)

        # Synchronization of received messages
        ats = message_filters.ApproximateTimeSynchronizer([rgb_sub, depth_sub], queue_size=5, slop=0.1)
        ats.registerCallback(self.callback)
        # ts = message_filters.TimeSynchronizer([rgb_sub, depth_sub], 1)
        # ts.registerCallback(self.callback)

        # OpenCV bridge to convert ROS image into OpenCV image
        self.bridge = CvBridge()

        # Publisher of a velocity commands        
        self.pub_vel = rospy.Publisher('/cmd_vel_mux/input/teleop', Twist, queue_size=1)
        # Publisher of a processed image
        self.image_pub = rospy.Publisher('/processed_image', Image, queue_size=1)
        
        # Creating aruco_dict with 5x5 bits with max 250 ids
        # Ids ranges from 0-249
        self.parameters = cv2.aruco.DetectorParameters_create()
        self.aruco_dict = cv2.aruco.Dictionary_get(cv2.aruco.DICT_5X5_250)

        # Velocity control message
        self.msg_vel = Twist()


	rospy.spin()
	

    def detect_aruco(self, img):
        """
        Wrapper around  OpenCV detectMarkers function
        Nothing to do here.
        :param img: cv image
        :return: list(dict(id: list(corners),...))
        """
        aruco_list = {}
        gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
        # lists of ids and the corners beloning to each id
        corners, ids, _ = cv2.aruco.detectMarkers(gray, self.aruco_dict, parameters=self.parameters)
        if len(corners):
            for k in range(len(corners)):
                temp_1 = corners[k]
                temp_1 = temp_1[0]
                temp_2 = ids[k]
                temp_2 = temp_2[0]
                aruco_list[temp_2] = temp_1
            return aruco_list

    def mark_Aruco(self, img, aruco_list):
        """
        Nothing to do here.
        :param img: opencv image
        :param aruco_list: list of detected aruco markers
        :return img: opencv image with drawn marker centers
        :return centers: centers of aruco markers
        """
        key_list = aruco_list.keys()
        centers = []
        font = cv2.FONT_HERSHEY_SIMPLEX
        for key in key_list:
            dict_entry = aruco_list[key]    
            centre = dict_entry[0] + dict_entry[1] + dict_entry[2] + dict_entry[3]
            centre[:] = [int(x / 4) for x in centre] 
            orient_centre = centre + [0.0,5.0]
            centre = tuple(centre)  
            orient_centre = tuple((dict_entry[0]+dict_entry[1])/2)
            centers.append(list(centre))
            cv2.circle(img,centre,1,(0,0,255),8)
            cv2.line(img,centre,orient_centre,(255,0,0),4) 
        return img, centers

    def callback(self, rgb, depth):
        """
        This transforms a ROS image into an OpenCV image, 
        calls for a corresponding processing method and publishes a processed ROS image.
        Nothing to do here.
        :param data: ROS RGB and depth images
        """
        try:
            cv_rgb_image = self.bridge.imgmsg_to_cv2(rgb, "bgr8")
            cv_depth_image = self.bridge.imgmsg_to_cv2(depth, "32FC1")
        except CvBridgeError as e:
            rospy.loginfo('ROS img -> cv2 img conversion failure')
            return None

	touche = self.getKey()
	if touche == 'n' and not self.searching:
	    print("Boutton 'n' detecté, debut de la recherche")
	    self.searching = True
	    self.search_start_time = rospy.get_time()
	   
	#Si on est en mode recherche

	if self.searching:
	    self.perform_search()
	    if self.mode == "circle":
            	cv_image = self.process_image_circle(cv_rgb_image, cv_depth_image)
            elif self.mode == "joker":
            	cv_image = self.process_random_image(cv_rgb_image, cv_depth_image)
	else:
            if self.mode == "circle":
                # Part I: red circle
                cv_image = self.process_image_circle(cv_rgb_image, cv_depth_image)
            elif self.mode == "joker":
                # Part II: a random image
                cv_image = self.process_random_image(cv_rgb_image, cv_depth_image)

        try:
            self.image_pub.publish(self.bridge.cv2_to_imgmsg(cv_image, "bgr8"))
        except CvBridgeError as e:
            rospy.loginfo('cv2 img -> ROS img conversion failure')

    def process_random_image(self, img, depth):
        """
        Suivi de l'image (Joker) via marqueurs ArUco et profondeur.
        """
        try:
            aruco_list = self.detect_aruco(img)
            img, centers = self.mark_Aruco(img, aruco_list)
        except Exception as e:
	    print("Image non trouvée")

            return img

        linear = 0.0
        angular = 0.0

        if len(centers) > 0:
            # On prend le premier marqueur détecté comme cible
            target_x = centers[0][0]
            target_y = centers[0][1]
            
            # 1. Rotation pour centrer la cible (Axe X)
            height, width, _ = img.shape
            center_screen = width / 2
            angular = 0.003 * (center_screen - target_x)
            
            # 2. Avance/Recul selon la profondeur (Axe Z)
            # On récupère la valeur de profondeur au centre du marqueur
            z_val = depth[int(target_y), int(target_x)]
            
            if not np.isnan(z_val):
                target_dist = 1.0 # Distance souhaitée en mètres
                linear = 0.4 * (z_val - target_dist)
	
        if linear != 0 or angular != 0:
		print("Image trouvé")
                self.searching = False
        	self.send_commands(linear, angular)
       
        return img
    
    def process_image_circle(self, img, depth):
        """
        Détection d'un cercle rouge et asservissement.
        """
        # Passage en HSV pour mieux isoler la couleur
        hsv = cv2.cvtColor(img, cv2.COLOR_BGR2HSV)
        
        # Définition de la plage du rouge (le rouge est aux deux extrémités du spectre H)
        lower_red1 = np.array([0, 70, 50])
        upper_red1 = np.array([10, 255, 255])
        mask1 = cv2.inRange(hsv, lower_red1, upper_red1)
        
        lower_red2 = np.array([170, 70, 50])
        upper_red2 = np.array([180, 255, 255])
        mask2 = cv2.inRange(hsv, lower_red2, upper_red2)
        
        mask = mask1 + mask2
        res = cv2.bitwise_and(img, img, mask=mask)
        gray = cv2.cvtColor(res, cv2.COLOR_BGR2GRAY)
        gray = cv2.medianBlur(gray, 5)

        # Détection de cercles avec la transformée de Hough
        circles = cv2.HoughCircles(gray, cv2.HOUGH_GRADIENT, 1, 20,
                                   param1=50, param2=15, minRadius=0, maxRadius=0)

        linear = 0.0
        angular = 0.0

        if circles is not None:
	    print("Cercle trouvé !")
	    self.searching = False
            circles = np.uint16(np.around(circles))
            for i in circles[0, :]:
                # i[0] est le centre X, i[1] est le centre Y
                cv2.circle(img, (i[0], i[1]), i[2], (0, 255, 0), 2)
                
                # Calcul de l'erreur par rapport au centre de l'image (pour l'axe X)
                height, width, _ = img.shape
                error_x = (width / 2) - i[0]
                
                # Commande angulaire proportionnelle
		if abs(error_x) > 20:
                	angular = 0.0005 * error_x
                
                # Lecture de la profondeur au centre du cercle
                dist = depth[i[1], i[0]]
                if not np.isnan(dist) and dist > 0:
                    # On veut rester à 1.0m de la cible
                    linear = 0.5 * (dist - 1.0)	

	    self.send_commands(linear, angular)

	else:
	    print("Cercle non trouvé !")
	
        return img

        
    def send_commands(self, linear, angular):
        """
        Nothing to do here.
        :param cmds: dictionary of velocity commands
        """
        self.msg_vel.linear.x = linear
        self.msg_vel.angular.z = angular
        self.pub_vel.publish(self.msg_vel)

    def getKey(self):
        tty.setraw(sys.stdin.fileno())
	rlist,_,_ = select.select([sys.stdin], [], [], 0.05)
	if rlist:
            key = sys.stdin.read(1)
	else:
	    key = ''
        termios.tcsetattr(sys.stdin, termios.TCSADRAIN, self.settings)
        return key


    def perform_search(self):
	"""effectue une rotation de  360° """
	
	current_time = rospy.get_time()
	
	if current_time - self.search_start_time > self.search_duration:
	    print(" Fin de la recherche, aucune cible trouvée.")
	    self.searching = False
	    self.send_commands(0.0, 0.0)
	    return
	
	self.send_commands(0.0, 0.5)


if __name__ == '__main__':
    if len(sys.argv) == 1:
        print("Looking for a circle")
        Node("circle")
    else:
        print("Looking for a {}".format(sys.argv[1]))
        Node(sys.argv[1])

