import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('detector_node'),
        'config',
        'detector_params.yaml'
    )
    
    # Linia do debugowania - wypisze w konsoli ścieżkę do używanego pliku
    print(f"Używany plik konfiguracyjny: {config}")

    return LaunchDescription([
        Node(
            package='detector_node',
            executable='detector_node',
            name='detector_node',
            parameters=[config],
            output='screen'
        )
    ])