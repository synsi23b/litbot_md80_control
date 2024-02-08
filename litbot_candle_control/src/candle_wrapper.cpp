#include "litbot_candle_control/candle_wrapper.hpp"
#include <hardware_interface/types/hardware_interface_type_values.hpp>
#include "rclcpp/rclcpp.hpp"
#include <chrono>
using namespace std::chrono_literals;
// #include <urdf/urdf/model.h>

// #include <chrono>
// using CallbackReturn = rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

namespace
{
auto const kLogger = rclcpp::get_logger("CandleWrapper");
}

namespace litbot_md80_control
{
	CandleWrapper::CandleWrapper()
	{}

	hardware_interface::CallbackReturn CandleWrapper::on_init(
		const hardware_interface::HardwareInfo & info)
	{
		if (
			hardware_interface::SystemInterface::on_init(info) !=
			hardware_interface::CallbackReturn::SUCCESS)
		{
			return hardware_interface::CallbackReturn::ERROR;
		}
		RCLCPP_INFO(kLogger, "Initializing ...please wait...");

		// read the joint infos connected to the hardware
		for(auto& it : info_.joints)
		{
		    if(it.parameters.find("md80_id") == it.parameters.end())
			{
				// this joint has no md80_id set, dont add
				RCLCPP_INFO(kLogger, "Skipping joint %s, no MD80 ID set", it.name.c_str());
				continue;
			}

			uint32_t id = std::stoi(it.parameters["md80_id"]);
			MotorCommand mot;
			mot.id = id;
			mot.name = it.name;
			commands_.push_back(mot);
			commsg_.drive_ids.push_back(id);

			JointData jd;
			jd.id = id;
			jd.name = it.name;
			// construct name as published by md80 node
			jd.name_md80 = "Joint " + it.parameters["md80_id"];
			joints_.insert({jd.name_md80, jd});

			RCLCPP_INFO(kLogger, "Added MD80 joint %s, ID %d", it.name.c_str(), id);
		}
		uint32_t count = commsg_.drive_ids.size();
		commsg_.target_position.resize(count, 0.0);
		commsg_.target_velocity.resize(count, 0.0);
		commsg_.target_torque.resize(count, 0.0);


		node_ = rclcpp::Node::make_shared("candle_wrapper_node");
		executor_ = std::make_shared<rclcpp::executors::MultiThreadedExecutor>();
		executor_->add_node(node_);
		spin_thread_ = std::make_unique<std::thread>(&CandleWrapper::sub_spin, this);
		md80_pub_ = node_->create_publisher<candle_ros2::msg::MotionCommand>("/md80/motion_command", 10);
		md80_sub_ = node_->create_subscription<sensor_msgs::msg::JointState>("/md80/joint_states", 10, std::bind(&CandleWrapper::md80_joint_state_fb, this, std::placeholders::_1));

		md80_enable_client_ = node_->create_client<candle_ros2::srv::GenericMd80Msg>("/candle_ros2_node/enable_md80s");
		md80_disable_client_ = node_->create_client<candle_ros2::srv::GenericMd80Msg>("/candle_ros2_node/disable_md80s");
		md80_add_motor_client_ = node_->create_client<candle_ros2::srv::AddMd80s>("/candle_ros2_node/add_md80s");

		// for(std::string& joint_name : joint_names)
		// 	joints.push_back(Joint(info_.hardware_parameters[joint_name + "_name"], std::stod(info_.hardware_parameters[joint_name + "_max_position"])));

		// urdf::Model model;
		// if (!model.initString(info_.original_xml)){
		// 	RCLCPP_ERROR(kLogger, "Failed to parse urdf file");
		// 	return hardware_interface::CallbackReturn::ERROR;
		// }
		// else
		// 	RCLCPP_INFO(kLogger, "Finished parsing urdf file");

		// for(Joint& joint : joints)
		// 	joint.urdf_upper_limit = model.getJoint(joint.name)->limits->upper;
		
			
		RCLCPP_INFO(kLogger, "Successfully Initialized!");

		return hardware_interface::CallbackReturn::SUCCESS;
	}

	void CandleWrapper::sub_spin()
	{
		RCLCPP_INFO(kLogger, "Spinning sub node");
		executor_->spin();
		executor_->remove_node(node_);
		RCLCPP_INFO(kLogger, "sub node stopped spinning");
	}

	void CandleWrapper::md80_joint_state_fb(const sensor_msgs::msg::JointState::SharedPtr msg)
	{
		// copy msg pointer to local storage, read out joint states during read()
		last_joint_msg_ = msg;
	}

	std::vector<hardware_interface::StateInterface> CandleWrapper::export_state_interfaces()
	{
		std::vector<hardware_interface::StateInterface> state_interfaces;

		for(auto& m: joints_)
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

		for(auto& m: commands_)
		{
			command_interfaces.push_back(hardware_interface::CommandInterface(
				m.name, hardware_interface::HW_IF_POSITION, &m.position));
		}
		return command_interfaces;
	}

	hardware_interface::CallbackReturn CandleWrapper::on_configure(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(kLogger, "Configuring ...please wait...");
		auto res = addmd80_service_call(md80_add_motor_client_);
		if(res == hardware_interface::CallbackReturn::SUCCESS)
		{
			res = generic_service_call(md80_enable_client_);
		}
		return res;
	}

	hardware_interface::CallbackReturn CandleWrapper::on_cleanup(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(kLogger, "Cleaning up ...please wait...");

		try {
			generic_service_call(md80_disable_client_);
			//std::this_thread::sleep_for(std::chrono::milliseconds(2000));
			executor_->cancel();
			printf("Joining...");
			spin_thread_->join();
			printf("Joined!");

			node_.reset();
			executor_.reset();
		} catch (std::exception& e) {
			RCLCPP_INFO(kLogger, "Error cleaning up!");
			RCLCPP_INFO(kLogger, e.what());
			return hardware_interface::CallbackReturn::ERROR;
		}

		RCLCPP_INFO(kLogger, "Successfully cleand up!");

		return hardware_interface::CallbackReturn::SUCCESS;
	}

	hardware_interface::CallbackReturn CandleWrapper::generic_service_call(rclcpp::Client<candle_ros2::srv::GenericMd80Msg>::SharedPtr client)
	{
		bool success = false;
		try {
			//std::this_thread::sleep_for(std::chrono::milliseconds(2000));
			auto req = std::make_shared<candle_ros2::srv::GenericMd80Msg::Request>();
			// copy drive ids from motion command message;
			req->drive_ids = commsg_.drive_ids;
			while (!client->wait_for_service(1s)) {
				if (!rclcpp::ok()) {
					RCLCPP_ERROR(kLogger, "Interrupted while waiting for the service. Exiting.");
					return hardware_interface::CallbackReturn::FAILURE;
				}
				RCLCPP_INFO(kLogger, "service %s not available, waiting again...", client->get_service_name());
			}
			auto result = client->async_send_request(req);
			auto futstate = result.wait_for(5s);
			// Wait for the result.
			if (futstate == std::future_status::ready)
			{
				auto glambda = [](auto a) { return a; };
				auto res = result.get();
				auto& drvs = res->drives_success;
				success = std::all_of(drvs.begin(), drvs.end(), glambda);
				if(success)
					RCLCPP_INFO(kLogger, "%s drives_success all motors", client->get_service_name());
				else
				{
					for(uint i = 0; i < drvs.size(); ++i)
					{
						RCLCPP_INFO(kLogger, "%s failed for Motor %d", client->get_service_name(), commsg_.drive_ids[i]);
					}
				}
			} else {
				RCLCPP_ERROR(kLogger, "Failed to call service %s", client->get_service_name());
			}
		} catch (std::exception& e) {
			RCLCPP_INFO(kLogger, "Error configuring hardware!");
			RCLCPP_INFO(kLogger, e.what());
			return hardware_interface::CallbackReturn::ERROR;
		}
		if(success)
			return hardware_interface::CallbackReturn::SUCCESS;
		return hardware_interface::CallbackReturn::FAILURE;
	}

	hardware_interface::CallbackReturn CandleWrapper::addmd80_service_call(rclcpp::Client<candle_ros2::srv::AddMd80s>::SharedPtr client)
	{
		bool success = false;
		try {
			//std::this_thread::sleep_for(std::chrono::milliseconds(2000));
			auto req = std::make_shared<candle_ros2::srv::AddMd80s::Request>();
			// copy drive ids from motion command message;
			req->drive_ids = commsg_.drive_ids;
			while (!client->wait_for_service(1s)) {
				if (!rclcpp::ok()) {
					RCLCPP_ERROR(kLogger, "Interrupted while waiting for the service. Exiting.");
					return hardware_interface::CallbackReturn::FAILURE;
				}
				RCLCPP_INFO(kLogger, "service %s not available, waiting again...", client->get_service_name());
			}
			auto result = client->async_send_request(req);
			auto futstate = result.wait_for(5s);
			// Wait for the result.
			if (futstate == std::future_status::ready)
			{
				auto glambda = [](auto a) { return a; };
				auto res = result.get();
				auto& drvs = res->drives_success;
				success = std::all_of(drvs.begin(), drvs.end(), glambda);
				if(success)
					RCLCPP_INFO(kLogger, "%s drives_success all motors; total motors: %d", client->get_service_name(), res->total_number_of_drives);
				else
				{
					for(uint i = 0; i < drvs.size(); ++i)
					{
						RCLCPP_INFO(kLogger, "%s failed to add Motor %d", client->get_service_name(), commsg_.drive_ids[i]);
					}
				}
			} else {
				RCLCPP_ERROR(kLogger, "Failed to call service %s", client->get_service_name());
			}
		} catch (std::exception& e) {
			RCLCPP_INFO(kLogger, "Error configuring hardware!");
			RCLCPP_INFO(kLogger, e.what());
			return hardware_interface::CallbackReturn::ERROR;
		}
		if(success)
			return hardware_interface::CallbackReturn::SUCCESS;
		return hardware_interface::CallbackReturn::FAILURE;
	}

	hardware_interface::CallbackReturn CandleWrapper::on_activate(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(kLogger, "Activating ...please wait...");
		
		// code that runs when starting the motors
		// e.g. setting controller parameters

		RCLCPP_INFO(kLogger, "Successfully activated!");

		return hardware_interface::CallbackReturn::SUCCESS;
	}

	hardware_interface::CallbackReturn CandleWrapper::on_deactivate(
		const rclcpp_lifecycle::State & /*previous_state*/)
	{
		RCLCPP_INFO(kLogger, "Deactivating ...please wait...");

		// code that runs when starting the motors

		RCLCPP_INFO(kLogger, "Successfully deactivated!");

		return hardware_interface::CallbackReturn::SUCCESS;
	}

	hardware_interface::return_type litbot_md80_control::CandleWrapper::read(const rclcpp::Time & time, const rclcpp::Duration & period)
	{
		try{
			if(last_joint_msg_)
			{
				sensor_msgs::msg::JointState::SharedPtr ptr;
				ptr.swap(last_joint_msg_);
				for(int i = 0; i<ptr->name.size(); ++i)
				{
					JointData &jd = joints_[ptr->name[i]];
					jd.position = ptr->position[i];
					jd.velocity = ptr->velocity[i];
					jd.torque = ptr->effort[i];
				}
			}
		} catch (std::exception &e) {
			RCLCPP_INFO(kLogger, "Error while reading joints");
			return hardware_interface::return_type::ERROR;
		}

		return hardware_interface::return_type::OK;
	}

	hardware_interface::return_type litbot_md80_control::CandleWrapper::write(const rclcpp::Time & time, const rclcpp::Duration & period)
	{
		try {
			uint i = 0;
			for(auto& it : commands_)
			{
				if(it.mode == 0)
				{
					commsg_.target_position[i] = it.position;
				}
				else if(it.mode == 1)
				{
					commsg_.target_velocity[i] = it.velocity;
				}
				else if(it.mode == 2)
				{
					commsg_.target_torque[i] = it.torque;
				}
				++i;
			}
			md80_pub_->publish(commsg_);
		} catch (std::exception e) {
			return hardware_interface::return_type::ERROR;	
		}

		return hardware_interface::return_type::OK;
	}

}

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(litbot_md80_control::CandleWrapper, hardware_interface::SystemInterface)