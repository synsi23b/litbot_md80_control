#ifndef LITROBOTICS_CONTROL__LITROBOTICS_HW_INTERFACE_HPP_
#define LITROBOTICS_CONTROL__LITROBOTICS_HW_INTERFACE_HPP_

#include <hardware_interface/system_interface.hpp>
#include <cstdlib>

#include "litrobotics_control/joint.hpp"
#include "litrobotics_control/microcontroller_comms.hpp"
#include "litrobotics_control/visibility_control.h"

#include <vector>

namespace litrobotics_control
{
	class LitroboticsHWIterface : public hardware_interface::SystemInterface
	{
		public:

			RCLCPP_SHARED_PTR_DEFINITIONS(LitroboticsHWIterface)

			LITROBOTICS_CONTROL_PUBLIC
			CallbackReturn on_init(const hardware_interface::HardwareInfo & info) override;

			LITROBOTICS_CONTROL_PUBLIC
			std::vector<hardware_interface::StateInterface> export_state_interfaces() override;

			LITROBOTICS_CONTROL_PUBLIC
			std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;

			LITROBOTICS_CONTROL_PUBLIC
			CallbackReturn on_configure(const rclcpp_lifecycle::State & previous_state) override;

			LITROBOTICS_CONTROL_PUBLIC
			CallbackReturn on_cleanup(const rclcpp_lifecycle::State & previous_state) override;        

			LITROBOTICS_CONTROL_PUBLIC
			CallbackReturn on_activate(const rclcpp_lifecycle::State & previous_state) override;

			LITROBOTICS_CONTROL_PUBLIC
			CallbackReturn on_deactivate(const rclcpp_lifecycle::State & previous_state) override;

			LITROBOTICS_CONTROL_PUBLIC
			hardware_interface::return_type read();

			LITROBOTICS_CONTROL_PUBLIC
			hardware_interface::return_type write();
			
			#ifdef ROS_HUMBLE
				LITROBOTICS_CONTROL_PUBLIC
				hardware_interface::return_type read(const rclcpp::Time & time, const rclcpp::Duration & period) override
				{read();}

				LITROBOTICS_CONTROL_PUBLIC
				hardware_interface::return_type write(const rclcpp::Time & time, const rclcpp::Duration & period) override
				{write();}
			#endif

		private:
			
			MicrocontrollerComms comms_;

			std::vector<Joint> joints;

			// std::vector<double> pos_states_;
			// std::vector<double> pos_commands_;
	};
}

#endif  // LITROBOTICS_CONTROL__LITROBOTICS_HW_INTERFACE_HPP_
