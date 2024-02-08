#ifndef LITBOT_MD80_CONTROL_CANDLE_WRAPPER_HPP_
#define LITBOT_MD80_CONTROL_CANDLE_WRAPPER_HPP_

#include <hardware_interface/system_interface.hpp>
#include <hardware_interface/types/hardware_interface_type_values.hpp>
#include <cstdlib>
#include <map>
#include <vector>
#include <thread>
#include <chrono>

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/joint_state.hpp>

#include "candle_ros2/msg/impedance_command.hpp"
#include "candle_ros2/msg/motion_command.hpp"
#include "candle_ros2/msg/position_pid_command.hpp"
#include "candle_ros2/msg/velocity_pid_command.hpp"
#include "candle_ros2/srv/add_md80s.hpp"
#include "candle_ros2/srv/generic_md80_msg.hpp"
#include "candle_ros2/srv/set_limits_md80.hpp"
#include "candle_ros2/srv/set_mode_md80s.hpp"

#include "litbot_candle_control/visibility_control.h"

using namespace std::chrono_literals;

namespace
{
auto const kLogger = rclcpp::get_logger("CandleWrapper");
}


namespace litbot_md80_control
{
	struct JointData {
		JointData() {
			id = 0;
			name_md80 = "";
			name = "";
			position = 0.0;
			velocity = 0.0;
			torque = 0.0;
		}
		uint32_t id;
		std::string name_md80;
		std::string name;
		double position;
		double velocity;
		double torque;
	};
	struct MotorCommand {
		MotorCommand() {
			id = 0;
			name = "";
			mode = 0;
			position = 0.0;
			velocity = 0.0;
			torque = 0.0;
		}
		uint32_t id;
		std::string name;
		uint32_t mode; // depending on the mode we construct the control message 0 = position 1 = velocity 2 = torque
		double position;
		double velocity;
		double torque;
	};

	class CandleWrapper : public hardware_interface::SystemInterface
	{
		public:

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			CandleWrapper();
			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			~CandleWrapper() = default;

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			hardware_interface::CallbackReturn on_init(const hardware_interface::HardwareInfo & info) override;

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			std::vector<hardware_interface::StateInterface> export_state_interfaces() override;

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			hardware_interface::CallbackReturn on_configure(const rclcpp_lifecycle::State & previous_state) override;

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			hardware_interface::CallbackReturn on_cleanup(const rclcpp_lifecycle::State & previous_state) override;        

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			hardware_interface::CallbackReturn on_activate(const rclcpp_lifecycle::State & previous_state) override;

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			hardware_interface::CallbackReturn on_deactivate(const rclcpp_lifecycle::State & previous_state) override;

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			hardware_interface::return_type read(const rclcpp::Time & time, const rclcpp::Duration & period);

			LITBOT_MD80_CONTROL__VISIBILITY_PUBLIC
			hardware_interface::return_type write(const rclcpp::Time & time, const rclcpp::Duration & period);

		private:

			void sub_spin();
			void md80_joint_state_fb(const sensor_msgs::msg::JointState::SharedPtr msg);
			hardware_interface::CallbackReturn generic_service_call(rclcpp::Client<candle_ros2::srv::GenericMd80Msg>::SharedPtr client);
			hardware_interface::CallbackReturn addmd80_service_call(rclcpp::Client<candle_ros2::srv::AddMd80s>::SharedPtr client);
			hardware_interface::CallbackReturn setmode_service_call(const std::vector<std::string>& modes);

			template<typename Client_t, typename Request_t>
			hardware_interface::CallbackReturn tmpl_service_call(Client_t& client, Request_t& request)
			{
				bool success = false;
				try {
					//std::this_thread::sleep_for(std::chrono::milliseconds(2000));
					//auto req = std::make_shared<SrvMsg::Request>();
					// copy drive ids from motion command message;
					//request->drive_ids = commsg_.drive_ids;
					while (!client->wait_for_service(1s)) {
						if (!rclcpp::ok()) {
							RCLCPP_ERROR(kLogger, "Interrupted while waiting for the service. Exiting.");
							return hardware_interface::CallbackReturn::FAILURE;
						}
						RCLCPP_INFO(kLogger, "service %s not available, waiting again...", client->get_service_name());
					}
					auto result = client->async_send_request(request);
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

			std::vector<MotorCommand> commands_;
			candle_ros2::msg::MotionCommand commsg_;
			std::map<std::string, JointData> joints_;
			std::shared_ptr<rclcpp::Node> node_;
			std::shared_ptr<rclcpp::executors::MultiThreadedExecutor> executor_ ;
			std::unique_ptr<std::thread> spin_thread_;
			// receive joint messages from md80 node to republish inside roscontrol
			rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr md80_sub_;
			// last received joint msg, copy during read()
			sensor_msgs::msg::JointState::SharedPtr last_joint_msg_;
			// send commands to the motors
			rclcpp::Publisher<candle_ros2::msg::MotionCommand>::SharedPtr md80_pub_;
			// std::vector<double> pos_states_;
			// std::vector<double> pos_commands_;
			rclcpp::Client<candle_ros2::srv::AddMd80s>::SharedPtr md80_add_motor_client_;
			rclcpp::Client<candle_ros2::srv::GenericMd80Msg>::SharedPtr md80_enable_client_;
			rclcpp::Client<candle_ros2::srv::GenericMd80Msg>::SharedPtr md80_disable_client_;
			rclcpp::Client<candle_ros2::srv::GenericMd80Msg>::SharedPtr md80_zero_client_;
			rclcpp::Client<candle_ros2::srv::SetModeMd80s>::SharedPtr md80_set_mode_client_;

			std::shared_ptr<candle_ros2::srv::AddMd80s::Request> md80_add_motor_request_;
			std::shared_ptr<candle_ros2::srv::GenericMd80Msg::Request> md80_generic_request_;
			std::shared_ptr<candle_ros2::srv::SetModeMd80s::Request> md80_set_mode_request_;
	};
}

#endif  // LITBOT_MD80_CONTROL_CANDLE_WRAPPER_HPP_
