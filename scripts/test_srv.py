#!/usr/bin/env python3

import sys
import rclpy
from rclpy.node import Node

from litrobotics_msgs.srv import SynRPCCommands
from std_msgs.msg import Float64MultiArray
from sensor_msgs.msg import JointState


class TestSrvNode(Node):
    def __init__(self):
        super().__init__("test_srv_node")

        self.client = self.create_client(SynRPCCommands, 'motor_commands')
        self.pub = self.create_publisher(Float64MultiArray, '/joint_group_position_controller/commands', 10)
        self.sub = self.create_subscription(JointState, '/joint_states', self.joint_states_cb ,10)
        while not self.client.wait_for_service(timeout_sec=1.0):
            self.get_logger().info('service not available, waiting again...')

        self.goal = 1.4

    def joint_states_cb(self, msg:JointState):
        print(msg.position)
        if self.goal>0:
            if msg.position[1] >= 1.3:
                self.goal = 0.
        else:
            if msg.position[1] <= 0.05:
                self.goal = 1.4
    
    def send_request(self, value=5000):
        # request = SynRPCCommands.Request()

        msg = Float64MultiArray()
        msg.data = [0., 0., 0., self.goal, 0.]
        # msg.data = [0.1,0.,0.,0.,0.]
        # msg.data = [0.0, 0.0, 0.0, 0.0, 0.0]
        print('sending',msg.data)
        
        self.pub.publish(msg)

        # msg.data = [0., 0., 0., value, 0.]
        # request.commands = msg
        # print("request about to be send")
        # future = self.client.call_async(request)
        # print("is this working")
        # rclpy.spin_until_future_complete(self, future)
        # print("request send")
        # return future.result()


def main(args=None):
    rclpy.init(args=args)
    node = TestSrvNode()


    rate = node.create_rate(20)
    while rclpy.ok():
        node.send_request()
        rclpy.spin_once(node)
        # node.
        # rate.sleep()
        # break
    node.destroy_node()

    # rclpy.spin(node)
    rclpy.shutdown()

if __name__ == '__main__':
    main()