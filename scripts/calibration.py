#!/usr/bin/env python3

from time import sleep

import rclpy
from rclpy.node import Node

import serial
import serial.tools.list_ports
import xml.etree.ElementTree as ET

import numpy as np

from litrobotics_control import synrpc_interface


class CalibrationNode(Node):
    def __init__(self):
        super().__init__("calibration_node")


def init_synrpc():
    # initialize interface
    synrpc_interface.init()

    # initialize motors
    for i in range(1, 6):
        # set configuration values for the stepper
        synrpc_interface.config_motor(i, False)
        # then initialize it to actually apply the new config
        synrpc_interface.init_motor(i)

    sleep(1)


def init_arduino():
    vendor_id = 0x2341
    product_id = 0x0043

    board_path = ''

    ports = list(serial.tools.list_ports.comports())
    for p in ports:
        if p.vid == vendor_id and p.pid == product_id:
            board_path = p.device
    if board_path == '':
        print("no board found")

    arduino = serial.Serial(port=board_path,
                            baudrate=9600,
                            bytesize=serial.EIGHTBITS,
                            parity=serial.PARITY_NONE,
                            timeout=1)

    sleep(1)

    return arduino


def run_motor(backward, idx=None, motor_speed=8000):
    if idx is None:
        motors = [True] * 5
    else:
        motors = [False] * 5
        motors[idx - 1] = True

    if backward:
        speed = [-motor_speed] * 5
    else:
        speed = [motor_speed] *5

    synrpc_interface.set_motor_speed(speed, motors)


def stop_motor(idx=None):
    if idx is None:
        motors = [True] * 5
    else:
        motors = [False] * 5
        motors[idx - 1] = True

    speed = [0] * 5
    synrpc_interface.set_motor_speed(speed, motors)


def read_values(arduino, idx=None):
    read_byte = False
    response = ""
    arduino.flushInput()
    arduino.flushOutput()

    while True:
        next_char = arduino.read().decode('utf-8')#

        if read_byte and next_char != '\n':
            response = response + next_char

        if next_char == '\n':
            if not read_byte:
                read_byte = True
                continue
            else:
                break

    # split response
    finger_vals = response.split('x')
    for i, val in enumerate(finger_vals):
        finger_vals[i] = float(val)

    if idx is not None:
        finger_vals = finger_vals[idx]

    return np.array(finger_vals)[::-1]


def calibrate(backward, arduino, idx=None):
    prev_val = read_values(arduino)
    run_motor(backward=backward)
    sleep(0.1)
    stop_motor(5)
    stop_motor(3)
    stop_motor(1)
    results = [None] * 5
    while True:
        prev_val = read_values(arduino)
        sleep(0.01)
        curr_val = read_values(arduino)
        sleep(0.01)

        diff_val = np.abs(prev_val - curr_val)

        print(diff_val, prev_val, curr_val)

        for idx, val in enumerate(diff_val):
            if val <= 0.06:
                stop_motor(idx+1)
                results[idx] = curr_val[idx]

        if not None in results:
            break

    return results


def store_values(max_position):
    filepath = '/home/lit-louis/projects_lit/litrobotics_ros2_ws/src/litrobotics_control/description/litrobotics.ros2_control.xacro'
    file_tree = ET.parse(filepath)
    file_root = file_tree.getroot()

    hardware = file_root.find('{http://www.ros.org/wiki/xacro}macro').find('ros2_control').find('hardware')

    for param in hardware.iterfind('param'):
        name = param.get('name')

        if name == 'left_thumb_max_position':
            param.text = str(max_position[0])
        elif name == 'left_index_max_position':
            param.text = str(max_position[1])
        elif name == 'left_middle_max_position':
            param.text = str(max_position[2])
        elif name == 'left_ring_max_position':
            param.text = str(max_position[3])
        elif name == 'left_pinky_max_position':
            param.text = str(max_position[4])

    file_tree.write(filepath)

    # fix the problem that its replacing 'xacro' by 'ns0'
    with open(filepath, 'r') as file:
        filedata = file.read()

    filedata = filedata.replace('ns0', 'xacro')

    with open(filepath, 'w') as file:
        file.write(filedata)


def main(args=None):
    rclpy.init(args=args)
    node = CalibrationNode()

    init_synrpc()
    arduino = init_arduino()

    max_position_back = calibrate(backward=True, arduino=arduino)
    sleep(0.5)
    max_position_front = calibrate(backward=False, arduino=arduino)

    print("results_max = ", max_position_back)
    print("results_min = ", max_position_front)
    weight = 0.6
    range = [round((x1 + weight*(x2-x1)), 2) for (x1, x2) in zip(max_position_back, max_position_front)]
    print("range = ", range)
    run_motor(backward=True)
    curr_val = read_values(arduino)
    prev_sign = np.sign(curr_val - range)
    stopped = np.array([False, False, False, False, False])
    while not np.all(stopped):
        curr_val = read_values(arduino)
        curr_sign = np.sign(curr_val - range)
        print(np.abs(curr_val - range), range, curr_val)

        for idx, val in enumerate(curr_val):
            if not stopped[idx] and (np.abs(val - range[idx]) <= 0.05 or curr_sign[idx]+prev_sign[idx]==0):
                stop_motor(idx+1)
                stopped[idx] = True
                print('Stopping Motor',idx+1, np.abs(val - range[idx]))
        prev_sign = curr_sign[:].copy()
    open_pos = read_values(arduino) # This now corresponds to a fully open hand
    closed_pos = max_position_front[:] # This now corresponds to a fully closed hand in the forward position (positive motor speed)

    range = (closed_pos - open_pos) + 0.01
    print('open_pos', open_pos)
    print('closed_pos', closed_pos)
    print('range', range)
    store_values(range)
    print('shutting down')
    rclpy.shutdown()


if __name__ == '__main__':
    try:
        main()
    except Exception as e:
        print(e.__str__())
        stop_motor()