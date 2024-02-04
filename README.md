# litrobotics_control

[`ros2_control`](https://control.ros.org/master/index.html) hardware interface and control configurations for the LIT Robot

## Dependencies

* [`hardware_interface`](https://control.ros.org/master/doc/ros2_control/hardware_interface/doc/writing_new_hardware_interface.html#) (installed with ROS 2 by default with the [`ros2_control`](https://control.ros.org/master/index.html) package)
* libserial (`sudo apt install libserial-dev`)
* pip install pyusb

## Running

After connecting the Arduino USB for reading hall sensor values, make sure the user has read and write permissions:

```bash
$ ll /dev/ttyACM0 
crw-rw-rw- 1 root dialout 166, 0 Jun 19 17:08 /dev/ttyACM0
```

In case the user does not have it, `crw-rw----` change the permissions using:

```bash
$ sudo chmod a+w /dev/ttyACM0
$ sudo chmod a+r /dev/ttyACM0
```

Additionally for setting udev rules for the USB as sudo:

```bash
$ sudo su
$ echo "SUBSYSTEM==\"usb\", ATTRS{idVendor}==\"0483\" ATTRS{idProduct}==\"5740\", ENV{ID_MM_DEVICE_IGNORE}=\"1\", MODE=\"0666\"" > /etc/udev/rules.d/99-synrpc.rules
$ udevadm control --reload-rules && udevadm trigger
```

To start the controller and rviz, run:

```bash
ros2 launch litrobotics_description litrobotics.launch.py
```

If everything is running successfully, you can send controller commands by publishing `std_msgs/Float64MultiArray` to the topic `/joint_group_velocity_controller/commands` or by calling the service `/motor_commands` with the type `SynRPCCommands.srv` from the[`litrobotics_msgs`](https://git.leap-in-time.de/lit-bot/litrobotics_common) package

## TODO

* Maybe using JointState or JointTrajectory controller might be better than just velocity for publishing (because of the joint specifications)
* Need to add the option to turn the hardware interface usage on and off as a launch file argument.
* Maybe better to clean up [`hall_sensor_arduino`](https://git.leap-in-time.de/lit-bot/hall_sensor_arduino) and use that as a submodule here and create corresponding objects in [microcontroller_comms.hpp](include/litrobotics_control/microcontroller_comms.hpp) and similarly for writing to the motors.
* Maybe integrate litrobotics_control into litrobotics_common
* Add flag in URDF wheter to load hardware or not
