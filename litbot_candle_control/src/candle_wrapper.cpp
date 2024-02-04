#include "litbot_candle_control/candle_wrapper.hpp"
#include <hardware_interface/types/hardware_interface_type_values.hpp>
#include "rclcpp/rclcpp.hpp"

// #include <urdf/urdf/model.h>

// #include <chrono>
// using CallbackReturn = rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

namespace litbot_md80_control
{
	hardware_interface::CallbackReturn CandleWrapper::on_init(
		const hardware_interface::HardwareInfo & info)
	{
		if (
			hardware_interface::SystemInterface::on_init(info) !=
			hardware_interface::CallbackReturn::SUCCESS)
		{
			return hardware_interface::CallbackReturn::ERROR;
		}
		// RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Initializing ...please wait...");
		// std::vector<std::string> joint_names;

		// // read the hardware info parameters from the ros2_control xacro
		// for(auto& it : info_.hardware_parameters)
		// 	if(it.first.compare(it.first.size()-5,5,"_name")==0)
		// 		joint_names.push_back(it.first.substr(0,it.first.size()-5));

		// for(std::string& joint_name : joint_names)
		// 	joints.push_back(Joint(info_.hardware_parameters[joint_name + "_name"], std::stod(info_.hardware_parameters[joint_name + "_max_position"])));

		// urdf::Model model;
		// if (!model.initString(info_.original_xml)){
		// 	RCLCPP_ERROR(rclcpp::get_logger("CandleWrapper"), "Failed to parse urdf file");
		// 	return hardware_interface::CallbackReturn::ERROR;
		// }
		// else
		// 	RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Finished parsing urdf file");

		// for(Joint& joint : joints)
		// 	joint.urdf_upper_limit = model.getJoint(joint.name)->limits->upper;
		
			
		RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Successfully Initialized!");

		return hardware_interface::CallbackReturn::SUCCESS;
	}

	std::vector<hardware_interface::StateInterface> CandleWrapper::export_state_interfaces()
	{
		std::vector<hardware_interface::StateInterface> state_interfaces;

		for(auto& m: motors_)
		{
			state_interfaces.push_back(hardware_interface::StateInterface(
				m.second.name, hardware_interface::HW_IF_POSITION, &m.second.position));
			state_interfaces.push_back(hardware_interface::StateInterface(
				m.second.name, hardware_interface::HW_IF_VELOCITY, &m.second.velocity));
			state_interfaces.push_back(hardware_interface::StateInterface(
				m.second.name, hardware_interface::HW_IF_EFFORT, &m.second.torque));
		}

		return state_interfaces;
	}

	std::vector<hardware_interface::CommandInterface> CandleWrapper::export_command_interfaces()
	{
		std::vector<hardware_interface::CommandInterface> command_interfaces;

		for(auto& m: motors_)
			command_interfaces.push_back(hardware_interface::CommandInterface(
				m.second.name, hardware_interface::HW_IF_POSITION, &m.second.cmd_pos));

		return command_interfaces;
	}

	hardware_interface::CallbackReturn CandleWrapper::on_configure(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Configuring ...please wait...");
		
		try {
			//comms_.connect(); 
			std::this_thread::sleep_for(std::chrono::milliseconds(2000));
		} catch (std::exception& e) {
			RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Error configuring hardware!");
			RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), e.what());
			return hardware_interface::CallbackReturn::ERROR;
		}

		//if(comms_.is_connected())
		//{	
			RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Successfully configured!");
			return hardware_interface::CallbackReturn::SUCCESS;
		//}
		// else
		// {
		// 	RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Failed configuring hardware!");
		// 	return hardware_interface::CallbackReturn::FAILURE;
		// }
	}

	hardware_interface::CallbackReturn CandleWrapper::on_cleanup(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Cleaning up ...please wait...");

		try {
			//comms_.disconnect(); 
			std::this_thread::sleep_for(std::chrono::milliseconds(2000));
		} catch (std::exception& e) {
			RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Error cleaning up!");
			RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), e.what());
			return hardware_interface::CallbackReturn::ERROR;
		}

		RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Successfully cleand up!");

		return hardware_interface::CallbackReturn::SUCCESS;
	}

	hardware_interface::CallbackReturn CandleWrapper::on_activate(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Activating ...please wait...");
		
		// code that runs when starting the motors
		// e.g. setting controller parameters

		RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Successfully activated!");

		return hardware_interface::CallbackReturn::SUCCESS;
	}

	hardware_interface::CallbackReturn CandleWrapper::on_deactivate(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Deactivating ...please wait...");

		// code that runs when starting the motors

		RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Successfully deactivated!");

		return hardware_interface::CallbackReturn::SUCCESS;
	}

	hardware_interface::return_type litbot_md80_control::CandleWrapper::read(const rclcpp::Time & time, const rclcpp::Duration & period)
	{
		try{
			//comms_.get_values(joints);
		} catch (std::exception &e) {
			RCLCPP_INFO(rclcpp::get_logger("CandleWrapper"), "Error while reading joints");
			return hardware_interface::return_type::ERROR;
		}

		return hardware_interface::return_type::OK;
	}

	hardware_interface::return_type litbot_md80_control::CandleWrapper::write(const rclcpp::Time & time, const rclcpp::Duration & period)
	{
		try{
			//comms_.set_values(joints);
		} catch (std::exception e) {
			return hardware_interface::return_type::ERROR;	
		}

		return hardware_interface::return_type::OK;
	}

}

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(litbot_md80_control::CandleWrapper, hardware_interface::SystemInterface)