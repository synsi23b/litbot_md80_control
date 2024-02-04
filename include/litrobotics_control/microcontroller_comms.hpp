#ifndef LITROBOTICS_CONTROL__MICROCONTROLLER_COMMS_HPP_
#define LITROBOTICS_CONTROL__MICROCONTROLLER_COMMS_HPP_

# define PI 3.14159265358979323846  /* pi */

#include "litrobotics_control/joint.hpp"

#include <libserial/SerialPort.h>
#include <libserial/SerialPortConstants.h>
#include <libserial/SerialStream.h>

#include <rclcpp/rclcpp.hpp>
#include <litrobotics_msgs/srv/syn_rpc_commands.hpp>

#include <cassert>
#include <cmath>
#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

template <typename T> int sgn(T val) {
    return (T(0) < val) - (val < T(0));
}

// class for handling all the communication from and to the microcontroller
class MicrocontrollerComms
{
	public:

		MicrocontrollerComms(int timeout=25, std::string port="/dev/ttyACM0", int stepper_speed=10000):
		timeout_ms(timeout), port_location(port), stepper_speed(stepper_speed)
		{}

		~MicrocontrollerComms()
		{
			disconnect();
		}
		
		// establish connection to the microcontroller here
		void connect()
		{
			serial_port.Open(port_location);
			serial_port.SetBaudRate(LibSerial::BaudRate::BAUD_9600);
			client_node = rclcpp::Node::make_shared("synrpc_client_node");
			commands_client = client_node->create_client<litrobotics_msgs::srv::SynRPCCommands>("motor_commands");
			while (!commands_client->wait_for_service(1s))
			{
				if (!rclcpp::ok())
					RCLCPP_ERROR(rclcpp::get_logger("rclcpp"), "Interrupted while waiting for the service. Exiting.");
				else
					RCLCPP_INFO(rclcpp::get_logger("rclcpp"), "service not available, waiting again...");
			}
		}

		void disconnect()
		{
			serial_port.FlushIOBuffers();
			serial_port.DrainWriteBuffer();
			serial_port.Close();
		}

		bool is_connected()
		{
			return serial_port.IsOpen() && serial_port.IsDataAvailable() && commands_client->service_is_ready();
		}

		void get_values(std::vector<Joint> &joints)
		{
			std::string response = "";
			char next_char = ' ';
			bool read_byte = false;
			serial_port.FlushIOBuffers();

			while(true)
			{	
				try
				{
					serial_port.ReadByte(next_char, timeout_ms);
				} catch(const std::exception& e) {
					RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "[MicrocontrollerComms::get_values] The ReadByte() call has timed out.");
				}

				if (read_byte && next_char != '\n')
					response = response + next_char;
				
				if (next_char == '\n')
				{
					if (!read_byte)
					{
						read_byte = true;
						continue;
					}
					else
						break;
				}
			}

			std::stringstream response_stream(response);
            std::string segment;
            std::vector<std::string> seglist;

            while(std::getline(response_stream, segment, 'x'))
                seglist.push_back(segment);

			assert(seglist.size() == joints.size());
			std::cout<<"Joints ";
			for(int i=joints.size()-1;i>=0;i--)
			{
				std::cout<<joints[i].name<<" ";
			}
			std::cout << std::endl;


			std::cout<<"Joint MaxPos ";
			for(int i=joints.size()-1;i>=0;i--)
			{
				std::cout<<joints[i].max_pos<<" ";
			}
			std::cout << std::endl;


			std::cout<<"Joint Limit ";
			for(int i=joints.size()-1;i>=0;i--)
			{
				std::cout<<joints[i].urdf_upper_limit<<" ";
			}
			std::cout << std::endl;


			std::cout<<"Joint readout ";
			for(int i=joints.size()-1;i>=0;i--)
			{
				std::cout<<std::stod(seglist[i])<<" ";
			}
			std::cout << std::endl;

			
			std::cout<<"Joint Pos ";
			// for(int i=0;i<joints.size();i++)
			for(int i=joints.size()-1;i>=0;i--)
			{
				joints[i].curr_pos = joints[i].urdf_upper_limit * std::stod(seglist[i]) / joints[i].max_pos;
				std::cout<<joints[i].curr_pos<<" ";
			}
			std::cout << std::endl;

			std::cout<<"Joint Goal ";
			// for(int i=0;i<joints.size();i++)
			for(int i=joints.size()-1;i>=0;i--)
			{
				std::cout<<joints[i].cmd_vel<<" ";
			}
			std::cout << std::endl;
		}

		void set_values(std::vector<Joint> joints)
		{
			commands_request.commands.data.clear();

			double cmd_vel;
			std::cout<<"Joint Diff ";
			// for(Joint j: joints)
			for(int i=joints.size()-1;i>=0;i--)
			{
				Joint j = joints[i];
				double diff = j.cmd_vel - j.curr_pos;
				std::cout<<diff<<" ";
				cmd_vel = stepper_speed * (fabs(diff) > 0.06) * sgn<double>(diff);
				// cmd_vel = cmd_vel * (3200 / (2 * PI));
				commands_request.commands.data.push_back(cmd_vel);
			}
			std::cout << std::endl;

			auto result = commands_client->async_send_request(std::make_shared<litrobotics_msgs::srv::SynRPCCommands::Request>(std::move(commands_request)));
			rclcpp::FutureReturnCode res = rclcpp::spin_until_future_complete(client_node, result); 
			if (res == rclcpp::FutureReturnCode::SUCCESS)
			{
				if(!result.get()->result)
					RCLCPP_ERROR(rclcpp::get_logger("synrpc_client_node"), "Service call returned false. Writing commands failed");
				// else
				// 	RCLCPP_INFO(rclcpp::get_logger("synrpc_client_node"), "Service call returned true.");
			}
			else
			{
				if(res == rclcpp::FutureReturnCode::TIMEOUT)
					RCLCPP_ERROR(rclcpp::get_logger("synrpc_client_node"), "Failed to call service to write commands, Timeout");
				else if(res == rclcpp::FutureReturnCode::INTERRUPTED)
					RCLCPP_ERROR(rclcpp::get_logger("synrpc_client_node"), "Failed to call service to write commands, Interrupted");
			}
		}
	
	private:

		LibSerial::SerialPort serial_port;
		std::shared_ptr<rclcpp::Node> client_node;
		rclcpp::Client<litrobotics_msgs::srv::SynRPCCommands>::SharedPtr commands_client;
		litrobotics_msgs::srv::SynRPCCommands::Request commands_request;
		litrobotics_msgs::srv::SynRPCCommands::Response commands_response;
		int timeout_ms;
		std::string response;
		std::string port_location;
		int stepper_speed;
};

#endif  // LITROBOTICS_CONTROL__MICROCONTROLLER_COMMS_HPP_