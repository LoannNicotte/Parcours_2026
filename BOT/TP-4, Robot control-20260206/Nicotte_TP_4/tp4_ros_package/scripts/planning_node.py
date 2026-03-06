#!/usr/bin/env python
# -*- coding: utf-8 -*-

import rospy
import math
import tf
from nav_msgs.msg import OccupancyGrid, Path
from geometry_msgs.msg import PoseStamped
from geometry_msgs.msg import PointStamped

class PlanningController:
    def __init__(self):
        rospy.init_node('planning_process')
        
        # Paramètres
        self.connectivity = rospy.get_param('~connectivity', 8) # 8 par défaut
        self.map_data = None

        # Subscribers (Ecouteurs)
        self.map_sub = rospy.Subscriber('/map', OccupancyGrid, self.map_callback)
        # Ecoute le clic "Publish Point" de Rviz
        self.goal_sub = rospy.Subscriber('/clicked_point', PointStamped, self.goal_callback)
        
        # Publisher (Afficheur)
        self.path_pub = rospy.Publisher('/computed_path', Path, queue_size=10)

	# Pour recup la position du robot
	self.listener = tf.TransformListener()
        
        rospy.loginfo("Node A* prêt (Mode: %d-connectivité)", self.connectivity)

    def map_callback(self, msg):
        self.map_data = msg

    def world_to_grid(self, x, y):
        """ Convertit des mètres (Rviz) en indices de pixels (Grille) """
        res = self.map_data.info.resolution
        origin_x = self.map_data.info.origin.position.x
        origin_y = self.map_data.info.origin.position.y
        i = int((x - origin_x) / res)
        j = int((y - origin_y) / res)
        return (i, j)

    def grid_to_world(self, i, j):
        """ Convertit des pixels en mètres pour Rviz """
        res = self.map_data.info.resolution
        origin_x = self.map_data.info.origin.position.x
        origin_y = self.map_data.info.origin.position.y
        x = i * res + origin_x
        y = j * res + origin_y
        return (x, y)

    def is_obstacle(self, pos):
        i, j = pos
        width = self.map_data.info.width
        height = self.map_data.info.height
        if i < 0 or i >= width or j < 0 or j >= height:
            return True
        index = i + j * width
        value = self.map_data.data[index]
        return value > 50 or value == -1

    def get_neighbors(self, pos):
        x, y = pos
        neighbors = []
        directions = [(0,1), (0,-1), (1,0), (-1,0)]
        if self.connectivity == 8:
            directions += [(-1,1), (-1,-1), (1,1), (1,-1)]
        
        for dx, dy in directions:
            nx, ny = x + dx, y + dy
            if not self.is_obstacle((nx, ny)):
                cost = math.sqrt(dx**2 + dy**2)
                neighbors.append(((nx, ny), cost))
        return neighbors

    def get_heuristic(self, p1, p2):
        dx, dy = abs(p1[0] - p2[0]), abs(p1[1] - p2[1])
        if self.connectivity == 4:
            return dx + dy # Manhattan
        return math.sqrt(dx**2 + dy**2) # Euclidienne

    def a_star(self, start, goal):
        open_list = {start: self.get_heuristic(start, goal)}
        closed_list = set()
        came_from = {}
        g_score = {start: 0}

        while open_list:
            current = min(open_list, key=open_list.get)
            if current == goal:
                return self.reconstruct_path(came_from, current)

            del open_list[current]
            closed_list.add(current)

            for neighbor, weight in self.get_neighbors(current):
                if neighbor in closed_list: continue
                tentative_g = g_score[current] + weight
                if tentative_g < g_score.get(neighbor, float('inf')):
                    came_from[neighbor] = current
                    g_score[neighbor] = tentative_g
                    open_list[neighbor] = tentative_g + self.get_heuristic(neighbor, goal)
        return None

    def reconstruct_path(self, came_from, current):
        path = [current]
        while current in came_from:
            current = came_from[current]
            path.append(current)
        return path[::-1]

    def goal_callback(self, msg):
        if self.map_data is None: return
        
        # 1. On fixe le départ au centre de la carte pour le test 
        # (Ou tu peux utiliser la position réelle du robot via TF)
	(trans, rot) = self.listener.lookupTransform('/map', 'base_link', rospy.Time(0))
        start_ij = self.world_to_grid(trans[0], trans[1])
        
        # 2. On convertit le clic Rviz en pixels
        goal_ij = self.world_to_grid(msg.point.x, msg.point.y)
        
        rospy.loginfo("Calcul du chemin...")
        path = self.a_star(start_ij, goal_ij)
        
        if path:
            self.publish_path(path)
            rospy.loginfo("Chemin trouvé et envoyé à Rviz !")
        else:
            rospy.logerr("Aucun chemin trouvé.")

    def publish_path(self, path_indices):
        path_msg = Path()
        path_msg.header.frame_id = "map"
        path_msg.header.stamp = rospy.Time.now()
        for (i, j) in path_indices:
            pose = PoseStamped()
            pose.header.frame_id = "map"
            x, y = self.grid_to_world(i, j)
            pose.pose.position.x = x
            pose.pose.position.y = y
            path_msg.poses.append(pose)
        
        self.path_pub.publish(path_msg)

if __name__ == "__main__":
    planner = PlanningController()
    rospy.spin()
