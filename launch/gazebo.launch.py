import os
from ament_index_python.packages import get_package_share_directory, get_package_share_path
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, ExecuteProcess, IncludeLaunchDescription, SetEnvironmentVariable
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import Command, LaunchConfiguration, PathJoinSubstitution, FindExecutable
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    # Package paths
    pkg_path = get_package_share_directory('dexhandv2_description')
    xacro_file = os.path.join(pkg_path, 'urdf', 'dexhandv2_cobot_right.xacro')
    
    # Set environment variable for Gazebo to find meshes
    gz_resource_path = SetEnvironmentVariable(
        name='GZ_SIM_RESOURCE_PATH',
        value=os.path.dirname(pkg_path)
    )
    
    # Launch arguments
    use_sim_time_arg = DeclareLaunchArgument(
        name='use_sim_time',
        default_value='true',
        description='Use simulation (Gazebo) clock if true'
    )
    
    # Robot description from xacro
    robot_description = ParameterValue(
        Command(['xacro ', xacro_file]),
        value_type=str
    )
    
    # Robot State Publisher - publishes TF and robot_description
    robot_state_publisher_node = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        parameters=[{
            'robot_description': robot_description,
            'use_sim_time': LaunchConfiguration('use_sim_time')
        }],
        output='screen'
    )
    
    # Start Gazebo with empty world
    start_gazebo = ExecuteProcess(
        cmd=['gz', 'sim', '-r', 'empty.sdf'],
        output='screen'
    )
    
    # Spawn entity in Gazebo using ros_gz_sim
    spawn_entity = Node(
        package='ros_gz_sim',
        executable='create',
        arguments=[
            '-name', 'dexhand_v2',
            '-topic', 'robot_description',
            '-x', '0.0',
            '-y', '0.0', 
            '-z', '0.5',
        ],
        output='screen'
    )
    
    # Bridge for Gazebo-ROS communication
    # Bridge joint command topics from ROS to Gazebo
    joint_names = [
        'R_Index_Pitch', 'R_Index_Flexor', 'R_Index_DIP',
        'R_Middle_Pitch', 'R_Middle_Flexor', 'R_Middle_DIP',
        'R_Ring_Pitch', 'R_Ring_Flexor', 'R_Ring_DIP',
        'R_Pinky_Pitch', 'R_Pinky_Flexor', 'R_Pinky_DIP',
        'R_Thumb_Pitch', 'R_Thumb_Flexor', 'R_Thumb_DIP'
    ]
    
    bridge_args = ['/clock@rosgraph_msgs/msg/Clock[gz.msgs.Clock']
    for joint in joint_names:
        topic = f'/model/dexhand_v2/joint/{joint}/cmd_pos'
        bridge_args.append(f'{topic}@std_msgs/msg/Float64]gz.msgs.Double')
    
    bridge = Node(
        package='ros_gz_bridge',
        executable='parameter_bridge',
        arguments=bridge_args,
        output='screen'
    )

    return LaunchDescription([
        gz_resource_path,
        use_sim_time_arg,
        robot_state_publisher_node,
        start_gazebo,
        spawn_entity,
        bridge,
    ])
