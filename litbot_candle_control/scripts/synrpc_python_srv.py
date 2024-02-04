#!/usr/bin/env python3

from time import sleep
import traceback
import rclpy
from rclpy.node import Node

from litrobotics_control import synrpc_interface

from litrobotics_msgs.srv import SynRPCCommands


class SynrpcServiceNode(Node):
    def __init__(self):
        super().__init__("synrpc_service_node")

        self.synrpc_command_srv = self.create_service(SynRPCCommands, 'motor_commands', self.motor_commands_callback)

        self.get_logger().info("Synrpc python service node started")


    def motor_commands_callback(self, request, response):
        try:
            motors = [True] * 5
            speed = [0] * 5

            for i in range(len(speed)):
                speed[i] = int(request.commands.data[i])
            self.get_logger().info('Current Speed: '+str(speed))
            synrpc_interface.set_motor_speed(speed, motors)

            response.result = True
        except Exception as e:
            # print(e.t)
            traceback.print_exc()
            response.result = False
        return response


def init_synrpc():
    # initialize interface
    synrpc_interface.init()

    # initialize motors
    for i in range(1, 6):
        # set configuration values for the stepper
        synrpc_interface.config_motor(i, False)

        # then initialize it to actually apply the new config
        synrpc_interface.init_motor(i)

    # give the usb a little time setup and spam the console before starting to ask questions
    sleep(1)


def main(args=None):
    rclpy.init(args=args)
    node = SynrpcServiceNode()

    init_synrpc()
    try:
        rclpy.spin(node)
    except Exception as e:
        traceback.print_exc()
    except KeyboardInterrupt:
        try:
            init_synrpc()
            motors = [True] * 5
            speed = [0] * 5

            for i in range(len(speed)):
                speed[i] = 0.
            synrpc_interface.set_motor_speed(speed, motors)
        except Exception as e:
            traceback.print_exc()
        
    print('Shutting Down Service Node')
    rclpy.shutdown()

if __name__ == '__main__':
    main()