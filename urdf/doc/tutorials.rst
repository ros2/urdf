Tutorials
=========

The tutorials build a package named ``urdf_tutorial`` in a new workspace.
Open a terminal and source your ROS 2 installation first.

.. contents::
   :local:

Printing the tree of a robot
----------------------------

This program loads a URDF file and prints its links and joints as a tree.
The robot of this tutorial has a base, two wheels, a caster and a lidar.
In the diagram the boxes are links and the ellipses are joints:

.. image:: images/two_wheels.png
   :alt: Tree of the two_wheels robot: base_link with two continuous wheel
         joints and two fixed joints for the caster and the lidar.

1. Create the package:

   .. code-block:: console

      $ mkdir -p ~/urdf_ws/src
      $ cd ~/urdf_ws/src
      $ ros2 pkg create urdf_tutorial --build-type ament_cmake --dependencies urdf rclcpp std_msgs

2. Save this robot as ``urdf_tutorial/urdf/two_wheels.urdf``:

   .. code-block:: xml
      :caption: urdf_tutorial/urdf/two_wheels.urdf

      <?xml version="1.0"?>
      <robot name="two_wheels">
        <link name="base_link">
          <visual>
            <geometry>
              <box size="0.4 0.3 0.1"/>
            </geometry>
          </visual>
        </link>

        <link name="left_wheel"/>
        <joint name="left_wheel_joint" type="continuous">
          <parent link="base_link"/>
          <child link="left_wheel"/>
          <origin xyz="0 0.17 0" rpy="-1.5708 0 0"/>
          <axis xyz="0 0 1"/>
        </joint>

        <link name="right_wheel"/>
        <joint name="right_wheel_joint" type="continuous">
          <parent link="base_link"/>
          <child link="right_wheel"/>
          <origin xyz="0 -0.17 0" rpy="-1.5708 0 0"/>
          <axis xyz="0 0 1"/>
        </joint>

        <link name="caster"/>
        <joint name="caster_joint" type="fixed">
          <parent link="base_link"/>
          <child link="caster"/>
          <origin xyz="-0.15 0 -0.05"/>
        </joint>

        <link name="lidar"/>
        <joint name="lidar_joint" type="fixed">
          <parent link="base_link"/>
          <child link="lidar"/>
          <origin xyz="0.1 0 0.1"/>
        </joint>
      </robot>

3. Save the program as ``urdf_tutorial/src/print_tree.cpp``:

   .. code-block:: cpp
      :caption: urdf_tutorial/src/print_tree.cpp

      #include <iostream>
      #include <string>

      #include "urdf/model.hpp"

      std::string joint_type(const urdf::Joint & joint)
      {
        switch (joint.type) {
          case urdf::Joint::REVOLUTE: return "revolute";
          case urdf::Joint::CONTINUOUS: return "continuous";
          case urdf::Joint::PRISMATIC: return "prismatic";
          case urdf::Joint::FLOATING: return "floating";
          case urdf::Joint::PLANAR: return "planar";
          case urdf::Joint::FIXED: return "fixed";
          default: return "unknown";
        }
      }

      void print_link(const urdf::Link & link, const std::string & indent)
      {
        std::cout << link.name << "\n";
        for (size_t i = 0; i < link.child_joints.size(); ++i) {
          const urdf::Joint & joint = *link.child_joints[i];
          std::cout << indent << "+- " << joint.name << " (" << joint_type(joint) << ") -> ";
          print_link(*link.child_links[i], indent + "   ");
        }
      }

      int main(int argc, char ** argv)
      {
        if (argc != 2) {
          std::cerr << "Usage: print_tree <file.urdf>\n";
          return 1;
        }

        urdf::Model model;
        if (!model.initFile(argv[1])) {
          std::cerr << "Failed to parse " << argv[1] << "\n";
          return 1;
        }

        std::cout << "Robot " << model.getName() << ": " << model.links_.size() << " links, "
                  << model.joints_.size() << " joints\n";
        print_link(*model.getRoot(), "");
        return 0;
      }

   ``child_joints`` and ``child_links`` are in the same order, so the joint at
   position *i* leads to the link at position *i*.

4. In ``urdf_tutorial/CMakeLists.txt``, add these lines before
   ``ament_package()``:

   .. code-block:: cmake
      :caption: urdf_tutorial/CMakeLists.txt (part 1)

      add_executable(print_tree src/print_tree.cpp)
      target_link_libraries(print_tree urdf::urdf)

      install(TARGETS print_tree DESTINATION lib/${PROJECT_NAME})
      install(DIRECTORY urdf DESTINATION share/${PROJECT_NAME})

5. Build the workspace and source it:

   .. code-block:: console

      $ cd ~/urdf_ws
      $ colcon build --packages-select urdf_tutorial
      $ source install/setup.bash

6. Run the program:

   .. code-block:: console

      $ ros2 run urdf_tutorial print_tree install/urdf_tutorial/share/urdf_tutorial/urdf/two_wheels.urdf
      Robot two_wheels: 5 links, 4 joints
      base_link
      +- caster_joint (fixed) -> caster
      +- left_wheel_joint (continuous) -> left_wheel
      +- lidar_joint (fixed) -> lidar
      +- right_wheel_joint (continuous) -> right_wheel

   The joints are sorted by name, not in the order of the file.

7. Try it with a broken description.
   Copy the file and rename the ``lidar`` link to ``laser``, so that
   ``lidar_joint`` points to a link that does not exist:

   .. code-block:: console

      $ sed 's/<link name="lidar"/<link name="laser"/' install/urdf_tutorial/share/urdf_tutorial/urdf/two_wheels.urdf > /tmp/broken.urdf
      $ ros2 run urdf_tutorial print_tree /tmp/broken.urdf
      Error:   Failed to build tree: child link [lidar] of joint [lidar_joint] not found
               at line 262 in .../urdfdom/urdf_parser/src/model.cpp
      [WARN] [1765800000.000000000] [urdf]: Failed to parse robot description using: urdf_xml_parser/URDFXMLParser
      Failed to parse /tmp/broken.urdf
      [ros2run]: Process exited with failure 1

   The first message comes from the URDF parser and says what is wrong.

.. tip::

   The ``urdfdom`` package installs two command line tools that do the same
   kind of checks without writing code:

   * ``check_urdf robot.urdf`` parses the file and prints the tree, or the
     error.
   * ``urdf_to_graphviz robot.urdf robot`` writes the tree as ``robot.gv`` and
     ``robot.pdf``.

Reading the description of a running robot
------------------------------------------

On a running robot, ``robot_state_publisher`` publishes the description on the
``/robot_description`` topic.
The topic uses the *transient local* durability, so a node that subscribes
later still receives the last message.

This node subscribes to the topic and prints the joints that can move.
It uses the package of the first tutorial.

1. Save the node as ``urdf_tutorial/src/description_listener.cpp``:

   .. code-block:: cpp
      :caption: urdf_tutorial/src/description_listener.cpp

      #include <memory>

      #include "rclcpp/rclcpp.hpp"
      #include "std_msgs/msg/string.hpp"
      #include "urdf/model.hpp"

      class DescriptionListener : public rclcpp::Node
      {
      public:
        DescriptionListener()
        : Node("description_listener")
        {
          subscription_ = create_subscription<std_msgs::msg::String>(
            "robot_description", rclcpp::QoS(1).transient_local(),
            [this](const std_msgs::msg::String & msg) {on_description(msg);});
        }

      private:
        void on_description(const std_msgs::msg::String & msg)
        {
          urdf::Model model;
          if (!model.initString(msg.data)) {
            RCLCPP_ERROR(get_logger(), "Failed to parse the robot description");
            return;
          }
          RCLCPP_INFO(get_logger(), "Received robot %s", model.getName().c_str());
          for (const auto & [name, joint] : model.joints_) {
            if (joint->type != urdf::Joint::FIXED) {
              RCLCPP_INFO(get_logger(), "Movable joint: %s", name.c_str());
            }
          }
        }

        rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;
      };

      int main(int argc, char ** argv)
      {
        rclcpp::init(argc, argv);
        rclcpp::spin(std::make_shared<DescriptionListener>());
        rclcpp::shutdown();
        return 0;
      }

2. In ``urdf_tutorial/CMakeLists.txt``, add these lines before
   ``ament_package()``:

   .. code-block:: cmake
      :caption: urdf_tutorial/CMakeLists.txt (part 2)

      add_executable(description_listener src/description_listener.cpp)
      target_link_libraries(description_listener
        rclcpp::rclcpp ${std_msgs_TARGETS} urdf::urdf)

      install(TARGETS description_listener DESTINATION lib/${PROJECT_NAME})

3. Build the workspace and source it:

   .. code-block:: console

      $ cd ~/urdf_ws
      $ colcon build --packages-select urdf_tutorial
      $ source install/setup.bash

4. Start ``robot_state_publisher`` with the robot of the first tutorial:

   .. code-block:: console

      $ cd ~/urdf_ws
      $ source install/setup.bash
      $ ros2 run robot_state_publisher robot_state_publisher --ros-args -p robot_description:="$(cat install/urdf_tutorial/share/urdf_tutorial/urdf/two_wheels.urdf)"
      [INFO] [1765800000.000000000] [robot_state_publisher]: Robot initialized

5. In a second terminal, start the listener:

   .. code-block:: console

      $ cd ~/urdf_ws
      $ source install/setup.bash
      $ ros2 run urdf_tutorial description_listener
      [INFO] [1765800000.000000000] [description_listener]: Received robot two_wheels
      [INFO] [1765800000.000000000] [description_listener]: Movable joint: left_wheel_joint
      [INFO] [1765800000.000000000] [description_listener]: Movable joint: right_wheel_joint

   The listener started after ``robot_state_publisher`` and still got the
   description, thanks to the transient local durability.

6. Stop both programs with ``Ctrl+C``.
