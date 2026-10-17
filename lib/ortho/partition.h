/**
 * @file
 * @brief function @ref partition, subroutine of @ref mkMaze
 */

/*************************************************************************
 * Copyright (c) 2011 AT&T Intellectual Property
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * which accompanies this distribution, and is available at
 * https://www.eclipse.org/org/documents/epl-2.0/EPL-2.0.html
 *
 * Contributors: Details at https://graphviz.org
 *************************************************************************/

#pragma once

#include <common/boxes.h>
#include <ortho/maze.h>
#include <stddef.h>

/**
 * @brief partitions space around cells (nodes) into rectangular tiles
 * @param[in] cells rectangular borders of user's input graph's nodes
 * @param[in] bb range of the space to partition
 * @returns array of the tiles
 */

boxes_t partition(cell *cells, size_t ncells, boxf bb);
