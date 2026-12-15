Parser plugins
==============

``urdf::Model`` does not parse the description itself.
It hands it to a parser plugin, loaded with
`pluginlib <https://github.com/ros/pluginlib>`_.
The ``urdf`` package installs the plugin for URDF XML,
``urdf_xml_parser/URDFXMLParser``.
Other packages can add plugins for other formats.

How the plugin is chosen
------------------------

Every parser plugin implements ``urdf::URDFParser``, from the
``urdf_parser_plugin`` package, with two methods:

``might_handle(data)``
   Return the position in ``data`` where the plugin became confident that the
   data is for it.
   For example, the URDF XML plugin returns the position of ``<robot``.
   A plugin that does not recognize the data returns ``data.size()`` or more.

``parse(data)``
   Parse the data and return a ``urdf::ModelInterfaceSharedPtr``, or
   ``nullptr`` on error.

``initString()`` and ``initFile()`` load every installed plugin and call
``might_handle()`` on each one.
The plugin with the smallest value parses the data.

.. image:: images/plugin_selection.png
   :alt: initString calls might_handle on every plugin, picks the smallest
         score, falls back to the URDF XML plugin when no plugin is confident,
         and then calls parse.

* If no plugin returns a value smaller than ``data.size()``, the URDF XML
  plugin is used anyway, so the error messages come from the URDF parser.
* There is no way to choose a plugin from the code.
  To stop a plugin from being used, uninstall it.
* Each call to ``initString()`` or ``initFile()`` loads the plugins again.

Writing a parser plugin
-----------------------

This example adds a plugin for a made-up format that describes a chain of links
in one line:

.. code-block:: text

   chain my_arm: base shoulder elbow wrist

The plugin turns it into URDF XML and parses it with the URDF parser of
``urdfdom``, so ``urdf::Model`` sees links joined by continuous joints.
The example uses the workspace and the ``print_tree`` program of
:doc:`tutorials`.

1. Create the package:

   .. code-block:: console

      $ cd ~/urdf_ws/src
      $ ros2 pkg create chain_parser --build-type ament_cmake --dependencies pluginlib urdf_parser_plugin urdfdom

2. Save the plugin as ``chain_parser/src/chain_parser.cpp``:

   .. code-block:: cpp
      :caption: chain_parser/src/chain_parser.cpp

      #include <sstream>
      #include <string>
      #include <vector>

      #include "urdf_parser/urdf_parser.h"
      #include "urdf_parser_plugin/parser.hpp"

      namespace chain_parser
      {

      class ChainParser : public urdf::URDFParser
      {
      public:
        size_t might_handle(const std::string & data) override
        {
          // Confident from the first character if the data starts with "chain ".
          return data.rfind("chain ", 0) == 0 ? 0 : data.size();
        }

        urdf::ModelInterfaceSharedPtr parse(const std::string & data) override
        {
          // "chain <name>: <link> <link> ..."
          const size_t colon = data.find(':');
          if (colon == std::string::npos) {
            return nullptr;
          }
          const std::string name = data.substr(6, colon - 6);
          std::istringstream stream(data.substr(colon + 1));
          std::vector<std::string> links;
          for (std::string link; stream >> link; ) {
            links.push_back(link);
          }

          std::string xml = "<robot name=\"" + name + "\">";
          for (size_t i = 0; i < links.size(); ++i) {
            xml += "<link name=\"" + links[i] + "\"/>";
            if (i > 0) {
              xml += "<joint name=\"" + links[i - 1] + "_to_" + links[i] + "\" type=\"continuous\">"
                "<parent link=\"" + links[i - 1] + "\"/><child link=\"" + links[i] + "\"/></joint>";
            }
          }
          xml += "</robot>";
          return urdf::parseURDF(xml);
        }
      };

      }  // namespace chain_parser

      #include "pluginlib/class_list_macros.hpp"
      PLUGINLIB_EXPORT_CLASS(chain_parser::ChainParser, urdf::URDFParser)

3. Describe the plugin in ``chain_parser/chain_parser.xml``.
   The base class must be ``urdf::URDFParser``:

   .. code-block:: xml
      :caption: chain_parser/chain_parser.xml

      <library path="chain_parser">
        <class name="chain_parser/ChainParser" type="chain_parser::ChainParser"
               base_class_type="urdf::URDFParser">
          <description>Parse a chain of links written in one line.</description>
        </class>
      </library>

4. In ``chain_parser/CMakeLists.txt``, add these lines before
   ``ament_package()``.
   The description file is exported for the ``urdf_parser_plugin`` package,
   which is where ``urdf::Model`` looks for plugins:

   .. code-block:: cmake
      :caption: chain_parser/CMakeLists.txt (part 1)

      add_library(chain_parser SHARED src/chain_parser.cpp)
      target_link_libraries(chain_parser
        pluginlib::pluginlib
        urdf_parser_plugin::urdf_parser_plugin
        urdfdom::urdfdom_model)

      install(TARGETS chain_parser
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION bin)

      pluginlib_export_plugin_description_file(urdf_parser_plugin chain_parser.xml)

5. Build the workspace and source it:

   .. code-block:: console

      $ cd ~/urdf_ws
      $ colcon build
      $ source install/setup.bash

6. Write a robot in the new format and print it with ``print_tree``:

   .. code-block:: console

      $ echo "chain my_arm: base shoulder elbow wrist" > /tmp/my_arm.chain
      $ ros2 run urdf_tutorial print_tree /tmp/my_arm.chain
      Robot my_arm: 4 links, 3 joints
      base
      +- base_to_shoulder (continuous) -> shoulder
         +- shoulder_to_elbow (continuous) -> elbow
            +- elbow_to_wrist (continuous) -> wrist

   ``print_tree`` did not change: ``urdf::Model`` found the new plugin and
   used it, because it was the only plugin confident about the data.

7. URDF files still go to the URDF XML plugin, because ``chain_parser``
   returns ``data.size()`` for them:

   .. code-block:: console

      $ ros2 run urdf_tutorial print_tree install/urdf_tutorial/share/urdf_tutorial/urdf/two_wheels.urdf
      Robot two_wheels: 5 links, 4 joints
      ...

8. To check which parser plugins are installed, list the plugins with base
   class ``urdf::URDFParser``:

   .. code-block:: console

      $ ros2 plugin list | grep -B1 urdf::URDFParser
      chain_parser:
          chain_parser/ChainParser [chain_parser::ChainParser] (base: urdf::URDFParser)
      --
      urdf:
          urdf_xml_parser/URDFXMLParser [urdf::URDFXMLParser] (base: urdf::URDFParser)
