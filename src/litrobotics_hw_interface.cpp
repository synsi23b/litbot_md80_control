#include "hardware_interface/types/hardware_interface_type_values.hpp"
#include "rclcpp/rclcpp.hpp"

#include "litrobotics_control/litrobotics_hw_interface.hpp"

#include <urdf/urdf/model.h>

#include <chrono>
using CallbackReturn = rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

namespace litrobotics_control
{
	CallbackReturn LitroboticsHWIterface::on_init(
		const hardware_interface::HardwareInfo & info)
	{
		if (
			hardware_interface::SystemInterface::on_init(info) !=
			CallbackReturn::SUCCESS)
		{
			return CallbackReturn::ERROR;
		}
		RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Initializing ...please wait...");
		std::vector<std::string> joint_names;

		// read the hardware info parameters from the ros2_control xacro
		for(auto& it : info_.hardware_parameters)
			if(it.first.compare(it.first.size()-5,5,"_name")==0)
				joint_names.push_back(it.first.substr(0,it.first.size()-5));

		for(std::string& joint_name : joint_names)
			joints.push_back(Joint(info_.hardware_parameters[joint_name + "_name"], std::stod(info_.hardware_parameters[joint_name + "_max_position"])));

		urdf::Model model;
		if (!model.initString(info_.original_xml)){
			RCLCPP_ERROR(rclcpp::get_logger("LitroboticsHWIterface"), "Failed to parse urdf file");
			return CallbackReturn::ERROR;
		}
		else
			RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Finished parsing urdf file");

		for(Joint& joint : joints)
			joint.urdf_upper_limit = model.getJoint(joint.name)->limits->upper;
		
			
		RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Successfully Initialized!");

		return CallbackReturn::SUCCESS;
	}

	std::vector<hardware_interface::StateInterface> LitroboticsHWIterface::export_state_interfaces()
	{
		std::vector<hardware_interface::StateInterface> state_interfaces;
		
		for(Joint& joint: joints)
		{
			state_interfaces.push_back(hardware_interface::StateInterface(
				joint.name, hardware_interface::HW_IF_POSITION, &joint.curr_pos));
			state_interfaces.push_back(hardware_interface::StateInterface(
				joint.name, hardware_interface::HW_IF_VELOCITY, &joint.curr_vel));
			state_interfaces.push_back(hardware_interface::StateInterface(
				joint.name, hardware_interface::HW_IF_EFFORT, &joint.curr_torque));
		}

		return state_interfaces;
	}

	std::vector<hardware_interface::CommandInterface> LitroboticsHWIterface::export_command_interfaces()
	{
		std::vector<hardware_interface::CommandInterface> command_interfaces;

		for(Joint& joint: joints)
			command_interfaces.push_back(hardware_interface::CommandInterface(
				joint.name, hardware_interface::HW_IF_POSITION, &joint.cmd_vel));

		return command_interfaces;
	}

	CallbackReturn LitroboticsHWIterface::on_configure(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Configuring ...please wait...");
		
		try {
			comms_.connect(); 
			std::this_thread::sleep_for(std::chrono::milliseconds(2000));
		} catch (std::exception& e) {
			RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Error configuring hardware!");
			RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), e.what());
			return CallbackReturn::ERROR;
		}

		if(comms_.is_connected())
		{	
			RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Successfully configured!");
			return CallbackReturn::SUCCESS;
		}
		else
		{
			RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Failed configuring hardware!");
			return CallbackReturn::FAILURE;
		}
	}

	CallbackReturn LitroboticsHWIterface::on_cleanup(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Cleaning up ...please wait...");

		try {
			comms_.disconnect(); 
			std::this_thread::sleep_for(std::chrono::milliseconds(2000));
		} catch (std::exception& e) {
			RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Error cleaning up!");
			RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), e.what());
			return CallbackReturn::ERROR;
		}

		RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Successfully cleand up!");

		return CallbackReturn::SUCCESS;
	}

	CallbackReturn LitroboticsHWIterface::on_activate(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Activating ...please wait...");
		
		// code that runs when starting the motors
		// e.g. setting controller parameters

		RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Successfully activated!");

		return CallbackReturn::SUCCESS;
	}

	CallbackReturn LitroboticsHWIterface::on_deactivate(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Deactivating ...please wait...");

		// code that runs when starting the motors

		RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Successfully deactivated!");

		return CallbackReturn::SUCCESS;
	}

	hardware_interface::return_type litrobotics_control::LitroboticsHWIterface::read(
		// const rclcpp::Time & /*time*/, const rclcpp::Duration & period
		)
	{
		try{
			comms_.get_values(joints);
		} catch (std::exception &e) {
			RCLCPP_INFO(rclcpp::get_logger("LitroboticsHWIterface"), "Error while reading joints");
			return hardware_interface::return_type::ERROR;
		}

		return hardware_interface::return_type::OK;
	}

	hardware_interface::return_type litrobotics_control::LitroboticsHWIterface::write(
		// const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/
		)
	{
		try{
			comms_.set_values(joints);
		} catch (std::exception e) {
			return hardware_interface::return_type::ERROR;	
		}

		return hardware_interface::return_type::OK;
	}

}

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(
  litrobotics_control::LitroboticsHWIterface, hardware_interface::SystemInterface)