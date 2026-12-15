Using urdf::Model
=================

The ``urdf`` package provides ``urdf::Model``, a C++ class that parses a robot
description and gives access to its links, joints and materials.

* The data structures (``urdf::Link``, ``urdf::Joint``, ``urdf::Material``, ...)
  come from `urdfdom_headers <https://github.com/ros/urdfdom_headers>`_.
* The parsing is done by parser plugins.
  The ``urdf`` package installs one for URDF XML; other formats can be added
  with new plugins, see :doc:`parser_plugins`.
* There is no Python API in this package.
  From Python, use ``urdf_parser_py`` (package ``urdfdom_py``).

.. image:: images/overview.png
   :alt: urdf::Model reads a file or a string, picks a parser plugin and fills
         the links, joints and materials.

Adding the dependency
---------------------

In ``package.xml``:

.. code-block:: xml

   <depend>urdf</depend>

In ``CMakeLists.txt``:

.. code-block:: cmake

   find_package(urdf REQUIRED)

   add_executable(my_node src/my_node.cpp)
   target_link_libraries(my_node urdf::urdf)

Include the header ``urdf/model.hpp``.

Loading a robot description
---------------------------

``urdf::Model`` has two methods to load a description.
Both return ``true`` on success and ``false`` on error.

``initFile(filename)``
   Read the file and parse its contents.

``initString(xml)``
   Parse a string.
   This is the usual case in ROS 2, where the description is read from the
   ``robot_description`` topic or parameter.

.. code-block:: cpp

   #include "urdf/model.hpp"

   urdf::Model model;
   if (!model.initFile("/path/to/robot.urdf")) {
     // The errors are already printed on the console.
     return 1;
   }

On error, the reason is printed on the console and the model keeps the contents
it had before the call.
On success, the previous contents are replaced.

``urdf::Model`` can be copied and moved.
A moved-from model can be loaded again with ``initFile()`` or ``initString()``.

Reading the model
-----------------

``urdf::Model`` inherits from ``urdf::ModelInterface``:

``getName()``
   Name of the robot, from ``<robot name="...">``.

``getRoot()``
   The root link, the only link that is not the child of a joint.

``getLink(name)`` and ``getJoint(name)``
   A link or joint by name, or ``nullptr`` if there is none with that name.

``getLinks(links)``
   Fill a ``std::vector<urdf::LinkSharedPtr>`` with all the links.

``links_``, ``joints_`` and ``materials_``
   Public ``std::map`` members, indexed by name.

Each ``urdf::Link`` has its ``inertial``, ``visual`` and ``collision`` elements
(the first ones, and all of them in ``visual_array`` and ``collision_array``),
its ``parent_joint``, and its ``child_joints`` and ``child_links``.
With them the tree can be walked from the root, see :doc:`tutorials`.

Each ``urdf::Joint`` has its ``type``, ``parent_link_name`` and
``child_link_name``, ``parent_to_joint_origin_transform``, ``axis``, and the
optional ``limits``, ``dynamics``, ``safety``, ``calibration`` and ``mimic``.
The optional elements are ``nullptr`` when they are not in the description.

What the parser checks
----------------------

The URDF XML parser rejects a description when:

* the XML is not valid, or the root element is not ``<robot>``;
* there are two links or two joints with the same name;
* a joint refers to a link that does not exist;
* there is not exactly one root link: two links without a parent joint, or no
  link without one (for example, a joint whose parent and child are the same
  link).

It does not check everything.
These descriptions are accepted without a warning:

* unknown elements and attributes, which are ignored;
* a ``<mimic>`` element that names a joint that does not exist;
* a link that is the child of two joints, which makes a loop when the robot
  still has one root link.

The format itself is described in the
`URDF specification <https://wiki.ros.org/urdf/XML>`_.
