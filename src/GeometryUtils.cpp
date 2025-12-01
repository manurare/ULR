#include <GeometryUtils.hpp>

Plane latticeGridFrom3DPoints(std::vector<glm::vec3> in3D, std::vector<glm::vec3> viewdirs, std::vector<glm::vec3> centers)
{
    // create a XY plane of 3D points
    size_t npoints = in3D.size();

    float mean_depth = 0;
    float min_x = INFINITY, max_x = -INFINITY;
    float min_y = INFINITY, max_y = -INFINITY;

    for(auto It = in3D.begin(); It != in3D.end(); ++It)
    {
        mean_depth += It->z;
        
        //min-max ranges of plane
        if (It->x < min_x) min_x = It->x;
        if (It->x > max_x) max_x = It->x;
        if (It->y < min_y) min_y = It->y;
        if (It->y > max_y) max_y = It->y;
    }

    glm::vec3 mean_viewdir(0), mean_center(0);
    for (int i=0; i < viewdirs.size(); ++i)
    {
        mean_viewdir += viewdirs[i];
        mean_center += centers[i];
    }
    mean_viewdir /= viewdirs.size();
    mean_viewdir = glm::normalize(mean_viewdir);
    mean_center /= centers.size();
    mean_depth /= npoints;

    std::vector<glm::vec3> proxyVertices;
    for (int i=0; i<PLANE_PROXY_RES; i++)
    {
        for (int j=0; j<PLANE_PROXY_RES; j++)
        {
            float xx = (float) j / (PLANE_PROXY_RES - 1) * (max_x - min_x) + min_x;
            float yy = (float) i / (PLANE_PROXY_RES - 1) * (max_y - min_y) + min_y;
            float zz = (mean_depth - mean_viewdir.x * xx - mean_viewdir.y * yy) / mean_viewdir.z;
            glm::vec3 point = glm::vec3(xx, -yy, zz); // SIBR datasets are X right, Y down, Z forward. We want openGL: X right, Y up, Z inward
            // std::cout << "point: " << glm::to_string(point) << std::endl;
            proxyVertices.push_back(point);
        }
    }

    glm::vec3 xaxis = proxyVertices[1] - proxyVertices[0];
    glm::vec3 yaxis = proxyVertices[PLANE_PROXY_RES] - proxyVertices[0];
    glm::vec3 normal = glm::normalize(glm::cross(xaxis, yaxis));
    std::cout << "normal: " << glm::to_string(normal) << std::endl;
    glm::mat3x3 rot = makeRotfromDirs(normal, mean_viewdir);
    std::cout << "rot: " << glm::to_string(rot) << std::endl;
    std::cout << "rot normal: " << glm::to_string(rot*normal) << std::endl;
    std::cout << "viewdir: " << glm::to_string(mean_viewdir) << std::endl;
    std::cout << "dot: " << glm::dot(rot * normal, mean_viewdir) << std::endl;

    // for (auto &p : proxyVertices)
    // {
    //     std::cout << "old: " << glm::to_string(p) << std::endl;
    //     p = p; // rotate to align with view direction
    //     std::cout << "new: " << glm::to_string(p) << std::endl;
    //     std::cout << "prod: " << glm::dot(p, mean_viewdir) << std::endl;
    // }

    std::vector<glm::ivec3> proxyIndices;
    for (int i=0; i<(PLANE_PROXY_RES - 1); i++)
    {
        for (int j=0; j<(PLANE_PROXY_RES - 1); j++)
        {
            int tl = i * PLANE_PROXY_RES + j;
            int tr = i * PLANE_PROXY_RES + j + 1;
            int bl = (i + 1) * PLANE_PROXY_RES + j;
            int br = (i + 1) * PLANE_PROXY_RES + j + 1;

            glm::ivec3 tl_tri {tl, tr, bl}; // top-left triangle
            glm::ivec3 br_tri {tr, br, bl}; // bottom-right triangle

            proxyIndices.push_back(tl_tri);
            proxyIndices.push_back(br_tri);
        }
    }

    Plane mesh(proxyVertices, proxyIndices);
    // mesh.exportToPLY("grid.ply");
    return mesh;
  }


std::unique_ptr<Mesh> shapeFromPoses(const std::vector<glm::vec3>& sfmPts, const std::vector<glm::vec3>& poses, const std::vector<glm::vec3>& viewdirs) 
{
    // Centroids
    glm::vec3 centroid_poses = centroid(poses);
    
    std::vector<glm::vec3> centered_poses(poses.size());
    std::transform(poses.begin(), poses.end(), centered_poses.begin(),
                   [centroid_poses](const glm::vec3& v) { return v - centroid_poses; });
                     
    // Principal Components (PC) of poses
    Eigen::MatrixXf X = Eigen::Map<Eigen::Matrix<float, 3, Eigen::Dynamic> >(&centered_poses[0].x, 3, poses.size());
    Eigen::Matrix3f cov = X * X.transpose() / static_cast<float>(poses.size());
    Eigen::SelfAdjointEigenSolver<Eigen::Matrix3f> eigen_solver(cov);
    Eigen::Matrix3f R = eigen_solver.eigenvectors();
    Eigen::Matrix evalues = eigen_solver.eigenvalues();

    // Vector of sorted eigenvalues
    std::vector<std::pair<float, Eigen::Vector3f>> a = {{evalues(0), R.col(0)}, 
                                                        {evalues(1), R.col(1)}, 
                                                        {evalues(2), R.col(2)}};

    std::sort(a.begin(), a.end(), 
              [](const std::pair<float, Eigen::Vector3f>& left, const std::pair<float, Eigen::Vector3f>& right) 
              {return left.first > right.first;});
    float l0 = a[0].first, l1 = a[1].first, l2 = a[2].first;

    // How much do we trust LLMs here?
    // Numerically safe tiny (relative to the largest eigenvalue)
    float max_ev = std::max(l0, std::numeric_limits<float>::min());
    float tiny = std::numeric_limits<float>::epsilon() * std::max(1.0f, max_ev);
    float rel_diff_tol = 0.2f;
    float ratio_thresh = 10.0f;

    auto safe_ratio = [&](float x, float y) {
        // returns x / max(y, tiny)
        return x / std::max(y, tiny);
    };

    auto rel_diff = [&](float x, float y) {
        // relative difference normalized by the larger magnitude
        float denom = std::max(std::max(std::abs(x), std::abs(y)), tiny);
        return std::abs(x - y) / denom;
    };

    // All similar?
    if (rel_diff(l0, l1) <= rel_diff_tol && rel_diff(l1, l2) <= rel_diff_tol) {
        auto cube = std::make_unique<Cube>();
        cube->fitProxy(sfmPts, viewdirs);
        return cube;
    }

    // Two similar: l0 ≈ l1 and both >> l2
    if (rel_diff(l0, l1) <= rel_diff_tol && safe_ratio(l1, l2) >= ratio_thresh) {
        auto plane = std::make_unique<Plane>();
        plane->fitProxy(sfmPts, viewdirs);
        return plane;
    }

    // One dominant: l0 >> l1 (and maybe l2)
    if (safe_ratio(l0, l1) >= ratio_thresh && safe_ratio(l0, l2) >= ratio_thresh) {
        float mean_dot = 0;
        glm::vec3 dominant_dir = ev3gv3(a[0].second);
        for (const auto& vd : viewdirs) mean_dot += glm::dot(vd, dominant_dir);
        mean_dot /= viewdirs.size();
        // If the view direction of cameras aligns with the dominant PC, then use a rod (extruded cube), else a plane
        if (abs(mean_dot) > 0.8){
          auto cube = std::make_unique<Cube>();
          cube->fitProxy(sfmPts, viewdirs);
          return cube;
        }else{
          auto plane = std::make_unique<Plane>();
          plane->fitProxy(sfmPts, viewdirs);
          return plane;
        }

    }

    // Default to cube
    auto cube = std::make_unique<Cube>();
    cube->fitProxy(sfmPts, viewdirs);
    return cube;
}

std::vector<glm::vec3> imagePlaneCoordsView(glm::vec4 viewport, glm::mat4 projMatrix)
{
    std::vector<glm::vec3> coords;

    float deltax = (float)viewport[2] / (IMAGE_GRID_RES - 1);
    float deltay = (float)viewport[3] / (IMAGE_GRID_RES - 1);
    float offset_x, offset_y = 0.5f;
    for (int i=0; i<IMAGE_GRID_RES; i++)
    {
        for (int j=0; j<IMAGE_GRID_RES; j++)
        {
            if (i == IMAGE_GRID_RES - 1) offset_y = 0.5f;
            else offset_y = 0.5f;
            if (j == IMAGE_GRID_RES - 1) offset_x = 0.5f;
            else offset_x = 0.5f;
            glm::vec3 pointViewport = {j*deltax + offset_x, i*deltay + offset_y, 1e-6f}; // 0.0f causes <-1.0f in clip coordinates
            glm::vec3 pointView = glm::unProject(pointViewport, glm::mat4(1), projMatrix, viewport);
            coords.push_back(glm::vec3{pointView[0], pointView[1], pointView[2]});
        }
    }

    return coords;
}

glm::mat3x3 makeRotfromDirs( glm::vec3 X, glm::vec3 Y )  
{  
    // https://math.stackexchange.com/questions/734707/how-to-rotate-a-3d-vector-to-be-parallel-to-another-3d-vector-using-quaternions

    glm::mat3x3 M;
    glm::vec3 cross = glm::normalize(glm::cross(X, Y));
    float angle = acos(glm::dot(X, Y));
    glm::quat q = glm::angleAxis(angle, cross);
    M = glm::mat3_cast(q);
    return M;
}

bool rayTriangleIntersection(glm::vec3 origin, glm::vec3 dir, Triangle& triangle, glm::vec3* intersection)
{
    constexpr float epsilon = std::numeric_limits<float>::epsilon();
    glm::vec3 edge1 = triangle.b - triangle.a;
    glm::vec3 edge2 = triangle.c - triangle.a;
    glm::vec3 ray_cross_e2 = cross(dir, edge2);
    float det = dot(edge1, ray_cross_e2);

    if (det > -epsilon && det < epsilon)
        return false;    // This ray is parallel to this triangle.

    float inv_det = 1.0 / det;
    glm::vec3 s = origin - triangle.a;
    float u = inv_det * dot(s, ray_cross_e2);

    if ((u < 0 && abs(u) > epsilon) || (u > 1 && abs(u-1) > epsilon))
        return false;

    glm::vec3 s_cross_e1 = cross(s, edge1);
    float v = inv_det * dot(dir, s_cross_e1);

    if ((v < 0 && abs(v) > epsilon) || (u + v > 1 && abs(u + v - 1) > epsilon))
        return false;

    // At this stage we can compute t to find out where the intersection point is on the line.
    float t = inv_det * dot(edge2, s_cross_e1);

    if (t > epsilon) // ray intersection
    {
        *intersection = glm::vec3(origin + dir * t);
        return true;
    }
    else // This means that there is a line intersection but not a ray intersection.
        return false;
}

std::vector<glm::vec3> rayProxyIntersection(Mesh& proxy, std::vector<glm::vec3> allVertexDirs, glm::vec3 origin)
{
  std::vector<glm::vec3> intersections;

  for (const auto& dir : allVertexDirs)
  {
    for (const auto& index : proxy.indices)
    {
      glm::vec3 intersection;
      Triangle triangle(
        proxy.vertices[index.x],
        proxy.vertices[index.y],
        proxy.vertices[index.z]
      );

      if (rayTriangleIntersection(origin, dir, triangle, &intersection))
      {
        intersections.push_back(intersection);
        break; // Found an intersection with this triangle, no need to check others
      }
    }
  }
  return intersections;
}

void report(triangulateio *io, int markers, int reporttriangles, int reportneighbors, int reportsegments,
            int reportedges, int reportnorms)
{
  int i, j;

  for (i = 0; i < io->numberofpoints; i++) {
    printf("Point %4d:", i);
    for (j = 0; j < 2; j++) {
      printf("  %.6g", io->pointlist[i * 2 + j]);
    }
    if (io->numberofpointattributes > 0) {
      printf("   attributes");
    }
    for (j = 0; j < io->numberofpointattributes; j++) {
      printf("  %.6g",
             io->pointattributelist[i * io->numberofpointattributes + j]);
    }
    if (markers) {
      printf("   marker %d\n", io->pointmarkerlist[i]);
    } else {
      printf("\n");
    }
  }
  printf("\n");

  if (reporttriangles || reportneighbors) {
    for (i = 0; i < io->numberoftriangles; i++) {
      if (reporttriangles) {
        printf("Triangle %4d points:", i);
        for (j = 0; j < io->numberofcorners; j++) {
          printf("  %4d", io->trianglelist[i * io->numberofcorners + j]);
        }
        if (io->numberoftriangleattributes > 0) {
          printf("   attributes");
        }
        for (j = 0; j < io->numberoftriangleattributes; j++) {
          printf("  %.6g", io->triangleattributelist[i *
                                         io->numberoftriangleattributes + j]);
        }
        printf("\n");
      }
      if (reportneighbors) {
        printf("Triangle %4d neighbors:", i);
        for (j = 0; j < 3; j++) {
          printf("  %4d", io->neighborlist[i * 3 + j]);
        }
        printf("\n");
      }
    }
    printf("\n");
  }

  if (reportsegments) {
    for (i = 0; i < io->numberofsegments; i++) {
      printf("Segment %4d points:", i);
      for (j = 0; j < 2; j++) {
        printf("  %4d", io->segmentlist[i * 2 + j]);
      }
      if (markers) {
        printf("   marker %d\n", io->segmentmarkerlist[i]);
      } else {
        printf("\n");
      }
    }
    printf("\n");
  }

  if (reportedges) {
    for (i = 0; i < io->numberofedges; i++) {
      printf("Edge %4d points:", i);
      for (j = 0; j < 2; j++) {
        printf("  %4d", io->edgelist[i * 2 + j]);
      }
      if (reportnorms && (io->edgelist[i * 2 + 1] == -1)) {
        for (j = 0; j < 2; j++) {
          printf("  %.6g", io->normlist[i * 2 + j]);
        }
      }
      if (markers) {
        printf("   marker %d\n", io->edgemarkerlist[i]);
      } else {
        printf("\n");
      }
    }
    printf("\n");
  }
}

std::tuple<int, int> triangulation(Mesh& proxy, const InputCamera& currCamera, vector<glm::ivec3>* imGridTriangles, vector<glm::vec3>* imGridVertices)
{
   // Triangulate image grid with proxy geometry
    GLint vp [4];
    glGetIntegerv (GL_VIEWPORT, vp); // x, y, width, height
    glm::vec4 vpGLM {vp[0], vp[1], vp[2], vp[3]};
    vector<glm::vec3> vertexGridViewVec = imagePlaneCoordsView(vpGLM, currCamera.perspective);
    vector<glm::vec3> proxyAndCentersViewVec = currCamera.world2ViewNearAndTex(proxy.vertices, vpGLM);
    vector<glm::vec3> allVertexDirs;
    imGridVertices->insert(imGridVertices->begin(), vertexGridViewVec.begin(), vertexGridViewVec.end());
    imGridVertices->insert(imGridVertices->end(), proxyAndCentersViewVec.begin(), proxyAndCentersViewVec.end());

    // triangle needs 2D double points
    std::vector<glm::dvec2> floatVec2(imGridVertices->size());

    std::transform(imGridVertices->begin(), imGridVertices->end(), floatVec2.begin(),
               [](const glm::vec3& v) { return glm::dvec2(v[0], v[1]); });

    size_t nVertices = vertexGridViewVec.size() + proxyAndCentersViewVec.size();
    assert (nVertices == floatVec2.size()), "Should be same size";

    int numberoftriangles;
    int *triangles;
    triangulateGridProxyCenters(&floatVec2[0].x, nVertices, &triangles, &numberoftriangles);
    
    for (int i = 0; i < numberoftriangles; ++i) {
      int idx0 = triangles[i * 3 + 0];
      int idx1 = triangles[i * 3 + 1];
      int idx2 = triangles[i * 3 + 2];
      imGridTriangles->push_back(glm::ivec3(idx0, idx1, idx2));
    }
    free(triangles);
    return {nVertices, numberoftriangles};
}

void triangulateGridProxyCenters(double *vertices, size_t nVertices, int** triangles, int* numberoftriangles)
{

    // See README to call triangle from program https://github.com/PhilipLudington/Triangle
    struct triangulateio in, out;

    in.numberofpoints = nVertices;
    in.numberofpointattributes = 0;
    in.pointlist = vertices;
    in.pointmarkerlist = (int *) NULL;
    in.numberofsegments = 0;
    in.numberofholes = 0;
    in.numberofregions = 0;

    /* Make necessary initializations so that Triangle can return a */
    /*   triangulation in `out' and a voronoi diagram in `vorout'.  */

    out.pointlist = (double *) NULL;            /* Not needed if -N switch used. */
    /* Not needed if -N switch used or number of point attributes is zero: */
    out.pointattributelist = (double *) NULL;
    out.pointmarkerlist = (int *) NULL; /* Not needed if -N or -B switch used. */
    out.trianglelist = (int *) NULL;          /* Not needed if -E switch used. */
    /* Not needed if -E switch used or number of triangle attributes is zero: */
    out.triangleattributelist = (double *) NULL;
    out.neighborlist = (int *) NULL;         /* Needed only if -n switch used. */
    /* Needed only if segments are output (-p or -c) and -P not used: */
    out.segmentlist = (int *) NULL;
    /* Needed only if segments are output (-p or -c) and -P and -B not used: */
    out.segmentmarkerlist = (int *) NULL;
    out.edgelist = (int *) NULL;             /* Needed only if -e switch used. */
    out.edgemarkerlist = (int *) NULL;   /* Needed if -e used and -B not used. */

    /* Triangulate the points.  Switches are chosen to read and write a  */
    /*   PSLG (p), preserve the convex hull (c), number everything from  */
    /*   zero (z), assign a regional attribute to each element (A), and  */
    /*   produce an edge list (e), a Voronoi diagram (v), and a triangle */
    /*   neighbor list (n).                                              */

    triangulate(const_cast<char*>("Qczen"), &in, &out, (struct triangulateio *) NULL);

    // return pointer of triangle indices
    *triangles = out.trianglelist;
    *numberoftriangles = out.numberoftriangles;

    // // Uncomment for writing .node file
    // std::ofstream fs("check.node");
    // if (!fs.is_open())
    // {
      // printf("error writing file\n");
      // exit(0);
    // }

    // fs << std::to_string(nVertices) << " 2 0 0\n";
    // for (int i=0; i<nVertices; ++i)
    // {
      // fs << std::to_string(i) + " " + std::to_string(vertices[i*2]) + " " + std::to_string(vertices[i*2 + 1]) + "\n";
    // }
    // 
    // fs.close();

    // free(in.pointlist);
    free(in.pointmarkerlist);
    free(out.pointlist);
    free(out.pointattributelist);
    free(out.pointmarkerlist);
    // free(out.trianglelist);
    free(out.triangleattributelist);
    free(out.neighborlist);
    free(out.segmentlist);
    free(out.segmentmarkerlist);
    free(out.edgelist);
    free(out.edgemarkerlist);
}