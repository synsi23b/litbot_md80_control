#ifndef LITROBOTICS_CONTROL__JOINT_HPP_
#define LITROBOTICS_CONTROL__JOINT_HPP_

#include <string>

class Joint
{
	public:

		std::string name = "";
		double max_pos = 0;
		double urdf_upper_limit;

		double curr_pos = 0;
		double curr_vel = 0;
		double curr_torque = 0;

		double cmd_vel = 0;

		Joint(const std::string &name, double max_pos)
		{
			this->name = name;
			this->max_pos = max_pos;
		}

};


#endif  // LITROBOTICS_CONTROL__JOINT_HPP_