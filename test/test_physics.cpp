#define CGLTF_IMPLEMENTATION
#define CGLTF_WRITE_IMPLEMENTATION
#include "../cgltf_write.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

#define COMPARE(a, b) \
	if ( a != b ) return -1;
#define COMPARE_STR(a, b) \
	if ( strcmp(a, b) != 0 ) return -1;

int main(int argc, char** argv)
{
	if (argc < 2)
	{
		printf("err\n");
		return -1;
	}

	cgltf_options options = {};
	cgltf_data* data0 = NULL;
	cgltf_result result = cgltf_parse_file(&options, argv[1], &data0);

	// Silently skip over files that are unreadable since this is a writing test.
	if (result != cgltf_result_success)
	{
		return result;
	}

	result = cgltf_write_file(&options, "out.gltf", data0);
	if (result != cgltf_result_success)
	{
		return result;
	}
	cgltf_data* data1 = NULL;
	result = cgltf_parse_file(&options, "out.gltf", &data1);
	if (result != cgltf_result_success)
	{
		return result;
	}

	if (data0->meshes_count != data1->meshes_count) {
		return -1;
	}
	
	if(data0->shapes_count != data1->shapes_count){
		return -1;
	}

	if (data0->physics_materials_count != data1->physics_materials_count) {
		return -1;
	}

	if (data0->physics_joints_count != data1->physics_joints_count) {
		return -1;
	}

	if (data0->physics_collision_filters_count != data1->physics_collision_filters_count) {
		return -1;
	}

	if (data0->shapes_count){
		for(size_t i = 0; i < data0->shapes_count; i++){
			COMPARE(data0->shapes[i].name,
			data1->shapes[i].name)
			COMPARE(data0->shapes[i].type,
			data1->shapes[i].type)
			switch(data0->shapes[i].type){
                        case cgltf_shape_type_plane:
							COMPARE(data0->shapes[i].shape.plane.double_sided,
							data1->shapes[i].shape.plane.double_sided)
							COMPARE(data0->shapes[i].shape.plane.is_finite_x,
							data1->shapes[i].shape.plane.is_finite_x)
							if(data0->shapes[i].shape.plane.is_finite_x){
								COMPARE(data0->shapes[i].shape.plane.size_x,
										data0->shapes[i].shape.plane.size_x)
							}
							COMPARE(data0->shapes[i].shape.plane.is_finite_y,
									data1->shapes[i].shape.plane.is_finite_y)
							if(data0->shapes[i].shape.plane.is_finite_y){
								COMPARE(data0->shapes[i].shape.plane.size_y,
										data0->shapes[i].shape.plane.size_y)
							}
							break;
                        case cgltf_shape_type_sphere:
							COMPARE(data0->shapes[i].shape.sphere.radius,
									data1->shapes[i].shape.sphere.radius)
							break;
                        case cgltf_shape_type_box:
							for(size_t j = 0 ; j < 3; j ++){
								COMPARE(data0->shapes[i].shape.box.size[j],
										data1->shapes[i].shape.box.size[j])
							}
							break;
                        case cgltf_shape_type_cylinder:
							COMPARE(data0->shapes[i].shape.cylinder.radius_top,
									data1->shapes[i].shape.cylinder.radius_top)
							COMPARE(data0->shapes[i].shape.cylinder.radius_bottom,
									data1->shapes[i].shape.cylinder.radius_bottom)
							COMPARE(data0->shapes[i].shape.cylinder.height,
									data1->shapes[i].shape.cylinder.height)
							break;
                        case cgltf_shape_type_capsule:
							COMPARE(data0->shapes[i].shape.capsule.radius_top,
									data1->shapes[i].shape.capsule.radius_top)
							COMPARE(data0->shapes[i].shape.capsule.radius_bottom,
									data1->shapes[i].shape.capsule.radius_bottom)
							COMPARE(data0->shapes[i].shape.capsule.height,
									data1->shapes[i].shape.capsule.height)
                          break;
                        }
		}
	}

	if (data0->physics_materials_count){
		for(size_t i = 0; i < data0->physics_materials_count; i++){
			COMPARE(data0->physics_materials[i].dynamic_friction,
					data1->physics_materials[i].dynamic_friction)
			COMPARE(data0->physics_materials[i].static_friction,
					data1->physics_materials[i].static_friction)
			COMPARE(data0->physics_materials[i].restitution,
					data1->physics_materials[i].restitution)
			COMPARE(data0->physics_materials[i].friction_combine,
					data1->physics_materials[i].friction_combine)
			COMPARE(data0->physics_materials[i].restitution_combine,
					data1->physics_materials[i].restitution_combine)
		}
	}
	
	if (data0->physics_joints_count){
		for(size_t i = 0; i < data0->physics_joints_count; i++){
			COMPARE(data0->physics_joints[i].drives_count,
					data1->physics_joints[i].drives_count)
			COMPARE(data0->physics_joints[i].limits_count,
					data1->physics_joints[i].limits_count)
			if(data0->physics_joints[i].limits_count){
				for(size_t j = 0; j < data0->physics_joints[i].limits_count; j++){
					COMPARE(data0->physics_joints[i].limits[j].angular_axes_count,
							data1->physics_joints[i].limits[j].angular_axes_count)
					COMPARE(data0->physics_joints[i].limits[j].linear_axes_count,
							data1->physics_joints[i].limits[j].linear_axes_count)
					for(size_t k = 0; k < data0->physics_joints[i].limits[j].linear_axes_count; k++){
						COMPARE(data0->physics_joints[i].limits[j].linear_axes[k],
								data1->physics_joints[i].limits[j].linear_axes[k])
					}
					for(size_t k = 0; k < data0->physics_joints[i].limits[j].angular_axes_count; k++){
						COMPARE(data0->physics_joints[i].limits[j].angular_axes[k],
								data1->physics_joints[i].limits[j].angular_axes[k])
					}
					COMPARE(data0->physics_joints[i].limits[j].damping,
							data1->physics_joints[i].limits[j].damping)
					COMPARE(data0->physics_joints[i].limits[j].stiffness,
							data1->physics_joints[i].limits[j].stiffness)
					COMPARE(data0->physics_joints[i].limits[j].has_max,
							data1->physics_joints[i].limits[j].has_max)
					if(data0->physics_joints[i].limits[j].has_max){
						COMPARE(data0->physics_joints[i].limits[j].max,
								data1->physics_joints[i].limits[j].max)
					}
					if(data0->physics_joints[i].limits[j].has_min){
						COMPARE(data0->physics_joints[i].limits[j].min,
								data1->physics_joints[i].limits[j].min)
					}
				}
			}
			if(data0->physics_joints[i].drives_count){
				for(size_t j = 0; j < data0->physics_joints[i].drives_count; j++){
					COMPARE(data0->physics_joints[i].drives[j].damping,
							data1->physics_joints[i].drives[j].damping)
					COMPARE(data0->physics_joints[i].drives[j].stiffness,
							data1->physics_joints[i].drives[j].stiffness)
					COMPARE(data0->physics_joints[i].drives[j].has_max_force,
							data1->physics_joints[i].drives[j].has_max_force)
					if(data0->physics_joints[i].drives[j].has_max_force){
						COMPARE(data0->physics_joints[i].drives[j].max_force,
								data1->physics_joints[i].drives[j].max_force)
					}
					COMPARE(data0->physics_joints[i].drives[j].axis,
							data1->physics_joints[i].drives[j].axis)
					COMPARE(data0->physics_joints[i].drives[j].mode,
							data1->physics_joints[i].drives[j].mode)
					COMPARE(data0->physics_joints[i].drives[j].type,
							data1->physics_joints[i].drives[j].type)
					COMPARE(data0->physics_joints[i].drives[j].has_position_target,
							data1->physics_joints[i].drives[j].has_position_target)
					if(data1->physics_joints[i].drives[j].has_position_target){
						COMPARE(data0->physics_joints[i].drives[j].position_target,
								data1->physics_joints[i].drives[j].position_target)
					}
					COMPARE(data0->physics_joints[i].drives[j].has_velocity_target,
							data1->physics_joints[i].drives[j].has_velocity_target)
					if(data1->physics_joints[i].drives[j].has_velocity_target){
						COMPARE(data0->physics_joints[i].drives[j].velocity_target,
								data1->physics_joints[i].drives[j].velocity_target)
					}
				}
			}
		}
	}

	if (data0->physics_collision_filters_count){
		for(size_t i = 0; i < data0->physics_collision_filters_count; i++){
			for(size_t j = 0; j < data0->physics_collision_filters[i].collision_systems_count; j++){
				COMPARE_STR(data0->physics_collision_filters[i].collision_systems[j],
						    data1->physics_collision_filters[i].collision_systems[j])
			}
			for(size_t j = 0; j < data0->physics_collision_filters[i].collide_with_systems_count; j++){
				COMPARE_STR(data0->physics_collision_filters[i].collide_with_systems[j],
							data1->physics_collision_filters[i].collide_with_systems[j])
			}
			for(size_t j = 0; j < data0->physics_collision_filters[i].not_collide_with_systems_count; j++){
				COMPARE_STR(data0->physics_collision_filters[i].not_collide_with_systems[j],
							data1->physics_collision_filters[i].not_collide_with_systems[j])
			}
		}
	}
	
	COMPARE(data0->nodes_count,
			data1->nodes_count)

	for(size_t i = 0; i < data0->nodes_count; i++){
		COMPARE(data0->nodes[i].has_physics_node,
				data1->nodes[i].has_physics_node);
		if(data0->nodes[i].has_physics_node){
			COMPARE(data0->nodes[i].physics_node.has_collider,
					data1->nodes[i].physics_node.has_collider)

			if(data0->nodes[i].physics_node.has_collider){
				cgltf_physics_material* pm0 = data0->nodes[i].physics_node.collider.physics_material;
				cgltf_physics_material* pm1 = data1->nodes[i].physics_node.collider.physics_material;
				if(pm0 == NULL  || pm1 == NULL){
					COMPARE(pm0, pm1)
				}else{
					COMPARE(pm0 - data0->physics_materials,
							pm1 - data1->physics_materials);
				}
				cgltf_physics_collision_filter* cf0 = data0->nodes[i].physics_node.collider.collision_filter;
				cgltf_physics_collision_filter* cf1 = data1->nodes[i].physics_node.collider.collision_filter;
				if(cf0 == NULL  || cf1 == NULL){
					COMPARE(cf0, cf1)
				}else{
					COMPARE(cf0 - data0->physics_collision_filters,
							cf1 - data1->physics_collision_filters);
				}

				cgltf_mesh* m0 = data0->nodes[i].physics_node.collider.geometry.mesh;
				cgltf_mesh* m1 = data1->nodes[i].physics_node.collider.geometry.mesh;
				if(m0 == NULL  || m1 == NULL){
					COMPARE(m0, m1)
				}else{
					COMPARE(m0 - data0->meshes,
							m1 - data1->meshes);
				}

				cgltf_shape* s0 = data0->nodes[i].physics_node.collider.geometry.shape;
				cgltf_shape* s1 = data1->nodes[i].physics_node.collider.geometry.shape;
				if(s0 == NULL  || s1 == NULL){
					COMPARE(s0, s1)
				}else{
					COMPARE(s0 - data0->shapes,
							s1 - data1->shapes);
				}
				COMPARE(data0->nodes[i].physics_node.collider.geometry.convex_hull,
						data1->nodes[i].physics_node.collider.geometry.convex_hull)
			}
			COMPARE(data0->nodes[i].physics_node.has_joint,
					data1->nodes[i].physics_node.has_joint)

			if(data0->nodes[i].physics_node.has_joint){
				cgltf_physics_joint* s0 = data0->nodes[i].physics_node.joint.joint;
				cgltf_physics_joint* s1 = data1->nodes[i].physics_node.joint.joint;
				if(s0 == NULL  || s1 == NULL){
					COMPARE(s0, s1)
				}else{
					COMPARE(s0 - data0->physics_joints,
							s1 - data1->physics_joints);
				}

				cgltf_node* m0 = data0->nodes[i].physics_node.joint.connected_node;
				cgltf_node* m1 = data1->nodes[i].physics_node.joint.connected_node;
				if(m0 == NULL  || m1 == NULL){
					COMPARE(m0, m1)
				}else{
					COMPARE(m0 - data0->nodes,
							m1 - data1->nodes);
				}

				COMPARE(data0->nodes[i].physics_node.joint.joint - data0->physics_joints,
						data1->nodes[i].physics_node.joint.joint - data1->physics_joints)

				COMPARE(data0->nodes[i].physics_node.joint.enable_collision,
						data1->nodes[i].physics_node.joint.enable_collision)
			}


			COMPARE(data0->nodes[i].physics_node.has_trigger,
					data1->nodes[i].physics_node.has_trigger)
			if(data0->nodes[i].physics_node.has_trigger){
				cgltf_physics_collision_filter* cf0 = data0->nodes[i].physics_node.trigger.collision_filter;
				cgltf_physics_collision_filter* cf1 = data0->nodes[i].physics_node.trigger.collision_filter;

				if(cf0 == NULL  || cf1 == NULL){
					COMPARE(cf0, cf1)
				}else{
					COMPARE(cf0 - data0->physics_collision_filters,
							cf1 - data1->physics_collision_filters);
				}

				cgltf_mesh* m0 = data0->nodes[i].physics_node.trigger.geometry.mesh;
				cgltf_mesh* m1 = data1->nodes[i].physics_node.trigger.geometry.mesh;
				if(m0 == NULL  || m1 == NULL){
					COMPARE(m0, m1)
				}else{
					COMPARE(m0 - data0->meshes,
							m1 - data1->meshes);
				}

				cgltf_shape* s0 = data0->nodes[i].physics_node.trigger.geometry.shape;
				cgltf_shape* s1 = data1->nodes[i].physics_node.trigger.geometry.shape;
				if(s0 == NULL  || s1 == NULL){
					COMPARE(s0, s1)
				}else{
					COMPARE(s0 - data0->shapes,
							s1 - data1->shapes);
				}
				COMPARE(data0->nodes[i].physics_node.trigger.geometry.convex_hull,
						data1->nodes[i].physics_node.trigger.geometry.convex_hull)

				COMPARE(data0->nodes[i].physics_node.trigger.nodes_count,
						data1->nodes[i].physics_node.trigger.nodes_count)

				cgltf_node** nodes0 = data0->nodes[i].physics_node.trigger.nodes;
				cgltf_node** nodes1 = data1->nodes[i].physics_node.trigger.nodes;

				if(nodes0 == NULL  || nodes1 == NULL){
					COMPARE(nodes0, nodes1)
				}else{
					for(size_t j = 0; j < data0->nodes[i].physics_node.trigger.nodes_count; j++){
						COMPARE(data0->nodes[j].physics_node.trigger.nodes[i] - data0->nodes,
								data1->nodes[j].physics_node.trigger.nodes[i] - data1->nodes)
					}
				}
			}

			COMPARE(data0->nodes[i].physics_node.has_motion,
					data1->nodes[i].physics_node.has_motion)
			if(data0->nodes[i].physics_node.has_motion)
			{
				COMPARE(data0->nodes[i].physics_node.motion.has_mass,
						data1->nodes[i].physics_node.motion.has_mass)
				if(data0->nodes[i].physics_node.motion.has_mass){
					COMPARE(data0->nodes[i].physics_node.motion.mass,
							data1->nodes[i].physics_node.motion.mass)
				}
				COMPARE(data0->nodes[i].physics_node.motion.has_center_of_mass,
						data1->nodes[i].physics_node.motion.has_center_of_mass)
				if(data0->nodes[i].physics_node.motion.has_center_of_mass){
					for(size_t j = 0; j < 3; j++ ){
						COMPARE(data0->nodes[i].physics_node.motion.center_of_mass[j],
								data1->nodes[i].physics_node.motion.center_of_mass[j])
					}
				}
				COMPARE(data0->nodes[i].physics_node.motion.has_inertia_diagonal,
						data1->nodes[i].physics_node.motion.has_inertia_diagonal)
				if(data0->nodes[i].physics_node.motion.has_inertia_diagonal){
					for(size_t j = 0; j < 3; j++ ){
						COMPARE(data0->nodes[i].physics_node.motion.inertia_diagonal[j],
								data1->nodes[i].physics_node.motion.inertia_diagonal[j])
					}
				}
				COMPARE(data0->nodes[i].physics_node.motion.has_inertia_orientation,
						data1->nodes[i].physics_node.motion.has_inertia_orientation)
				if(data0->nodes[i].physics_node.motion.has_inertia_orientation){
					for(size_t j = 0; j < 4; j++ ){
						COMPARE(data0->nodes[i].physics_node.motion.inertia_orientation[j],
								data1->nodes[i].physics_node.motion.inertia_orientation[j])
					}
				}
				COMPARE(data0->nodes[i].physics_node.motion.is_kinematic,
						data1->nodes[i].physics_node.motion.is_kinematic)
				COMPARE(data0->nodes[i].physics_node.motion.gravity_factor,
						data1->nodes[i].physics_node.motion.gravity_factor)
				for(size_t j = 0; j < 3; j++ ){
					COMPARE(data0->nodes[i].physics_node.motion.linear_velocity[j],
							data1->nodes[i].physics_node.motion.linear_velocity[j])
					COMPARE(data0->nodes[i].physics_node.motion.angular_velocity[j],
							data1->nodes[i].physics_node.motion.angular_velocity[j])
				}
				
			}
		}
	}


	cgltf_free(data1);
	cgltf_free(data0);
	return cgltf_result_success;
}
