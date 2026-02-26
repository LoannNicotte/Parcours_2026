#!/usr/bin/env python
#-*- coding: utf-8 *-*
import rospy
import numpy as np
import sys
import sensor_msgs
import struct
import random
from sensor_msgs import point_cloud2
from geometry_msgs.msg import Transform
from geometry_msgs.msg import Vector3
from geometry_msgs.msg import Quaternion
from sensor_msgs.msg import PointCloud2
import tf

# Definition of class
class Estimation_Node:
    def __init__(self, node_name):
	self.print_time = 0	

        self.nname = node_name 	#Giving a name for the ROS node

        rospy.init_node(self.nname, anonymous=True) #ROS node initialization

	self.num_of_plane_points = 100 # This sets a minimum number of points used to estimate a 3D plane

	self.plane_params = {"red":[-1]*4, "green":[-1]*4, "blue":[-1]*4} # A dictionnary holding the plane parameters, 4 per plane equation ax+by+cz+d = 0

	self.plane_points = {"red":[], "green":[], "blue":[]}

	self.feature_pose = Transform(Vector3(0, 0, 0.5), tf.transformations.quaternion_from_euler(0, 0, 0)) # This will hold the 6DOF pose of the feature, by a 3D vector for the translation and a quaternion for the rotation

	self.linear_solution = [] # This will hold the point of planes intersection obtained by solving a 3x3 linear system of equations
	
	point_cloud_sub = rospy.Subscriber("/camera/depth/points", PointCloud2, self.estimate_pose_callback) # ROS topic subscription

	self.br = tf.TransformBroadcaster()

	rospy.spin() # Initiate the ROS loop

    def empty_points(self):
	self.plane_points["red"] = []
	self.plane_points["green"] = []
	self.plane_points["blue"] = []

    def estimate_plane(self, points):
	# on prend 100 points aleatoirement
	sample = random.sample(points, self.num_of_plane_points)
	H = np.array(sample)
	y = np.full((self.num_of_plane_points, 1), -1.0)

	n = np.linalg.lstsq(H, y, rcond=-1)[0]
	return n.flatten()

    def estimate_pose_callback(self, pointcloud_msg):
	self.print_time += 1
	#print 'Received PointCloud2 message. Reading data...'
	point_list = sensor_msgs.point_cloud2.read_points(pointcloud_msg, skip_nans=True, field_names = ("x", "y", "z", "rgb"))

	#print 'Retrieving coordinates and colors...'
	for point in point_list:
	    rgb = struct.unpack('BBBB', struct.pack('f', point[3]))

	    if rgb[2] > 100 and rgb[0] < 20 and rgb[1] < 20: # If dominant red point, concatenate it
		self.plane_points["red"] += [[point[0], point[1], point[2]]]
	    elif rgb[1] > 100 and rgb[0] < 20 and rgb[2] < 20: # If dominant green point, concatenate it
		self.plane_points["green"] += [[point[0], point[1], point[2]]]
	    elif rgb[0] > 100 and rgb[2] < 20 and rgb[1] < 20: # If dominant blue point, concatenate it
		self.plane_points["blue"] += [[point[0], point[1], point[2]]]

	# Test if there are sufficient points for each plane
	if len(self.plane_points["red"]) < self.num_of_plane_points or len(self.plane_points["green"]) < self.num_of_plane_points or len(self.plane_points["blue"]) < self.num_of_plane_points:
		self.empty_points()
		print("[" + str(self.print_time) + "] le nombre de points est inssufisant")
		return

	# Estimate the plane equation for each colored point set using Least Squares algorithm
	n_red = self.estimate_plane(self.plane_points["red"])
	n_green = self.estimate_plane(self.plane_points["green"])
	n_blue = self.estimate_plane(self.plane_points["blue"])

	# Verify that each pair of 3D planes are approximately orthogonal to each other
	# On normalise les vecteur normaux
	v_x = n_red /  np.linalg.norm(n_red)
	v_y = n_green /  np.linalg.norm(n_green)
	v_z = n_blue /  np.linalg.norm(n_blue)

	# On verifie que le produit scalaire de ces vecteurs soit proche de zero
	if abs(np.dot(v_x, v_y)) > 0.5 or abs(np.dot(v_x, v_z)) > 0.5 or abs(np.dot(v_y, v_z)) > 0.5:
		self.empty_points()
		print("[" + str(self.print_time) + "] Probleme d'orthogonalité, les 3 plans ne semblent pas orthogonaux")
		return

	# Feature detection
	# Solve 3x3 linear system of equations given by the three intersecting planes, in order to find their point of intersection
	A = np.array([n_red, n_green, n_blue])
	B = np.array([-1, -1, -1])
	try:
		intersection = np.linalg.solve(A,B)
	except np.linalg.LinAlgError:
		self.empty_points()
		print("[" + str(self.print_time) + "] Probleme lors du calcule de l'intersection")
		return
		

	# Obtain z-axis (blue) vector as the vector orthogonal to the 3D plane defined by the red (x-axis) and the green (y-axis)
	v_z = np.cross(v_x, v_y)
	v_z = v_z / np.linalg.norm(v_z)

	# Obtain y-axis (green) vector as the vector orthogonal to the 3D plane defined by the blue (z-axis) and the red (x-axis)
	v_y = np.cross(v_z, v_x)
	v_y = v_y / np.linalg.norm(v_y)
	
	# Construct the 3x3 rotation matrix whose columns correspond to the x, y and z axis respectively
	R = np.column_stack((v_x, v_y, v_z))

	# Obtain the corresponding euler angles from the previous 3x3 rotation matrix
	M = np.identity(4)
	M[:3,:3] = R

	quat = tf.transformations.quaternion_from_matrix(M)

	# Set the translation part of the 6DOF pose 'self.feature_pose'
	self.feature_pose.translation.x = intersection[0]
	self.feature_pose.translation.y = intersection[1]
	self.feature_pose.translation.z = intersection[2]

	# Set the rotation part of the 6DOF pose 'self.feature_pose'
	self.feature_pose.rotation = quat

	# Publish the transform using the data stored in the 'self.feature_pose'
	self.br.sendTransform((self.feature_pose.translation.x, self.feature_pose.translation.y, self.feature_pose.translation.z), self.feature_pose.rotation, rospy.Time.now(), "corner_6dof_pose", "camera_depth_optical_frame") 
	print("[" + str(self.print_time) + "] Intersection des 3 plans correctement trouvé")

	# Empty points
        self.empty_points()

if __name__ == '__main__':
    my_estim_object = Estimation_Node('my_estimation_node')
