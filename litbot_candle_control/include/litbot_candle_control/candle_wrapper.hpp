#ifndef LITBOT_MD80_CONTROL_CANDLE_WRAPPER_HPP_
#define LITBOT_MD80_CONTROL_CANDLE_WRAPPER_HPP_

#include <hardware_interface/system_interface.hpp>
#include <cstdlib>
#include <map>

#include "candle_ros2/msg/impedance_command.hpp"
#include "candle_ros2/msg/motion_command.hpp"
#include "candle_ros2/msg/position_pid_command.hpp"
#include "candle_ros2/msg/velocity_pid_command.hpp"
#include "candle_ros2/srv/add_md80s.hpp"
#include "candle_ros2/srv/generic_md80_msg.hpp"
#include "candle_ros2/srv/set_limits_md80.hpp"
#include "candle_ros2/srv/set_mode_md80s.hpp"
#include "litbot_candle_control/visibility_control.h"

#include <vector>

namespace litbot_md80_control
{
	struct MotorData {
		uint32_t motorid;
		std::string name;
		double position;
		double velocity;
		double torque;
		double cmd_pos;
		double cmd_vel;
		double cmd_tor;
		uint32_t whatever;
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
			
			//MicrocontrollerComms comms_;

			std::map<uint, MotorData> motors_;

			// std::vector<double> pos_states_;
			// std::vector<double> pos_commands_;
	};
}

#endif  // LITBOT_MD80_CONTROL_CANDLE_WRAPPER_HPP_
