# Tests

`scripts/test_geometry.sh` builds the world of the reference with `lorentzet-geometry` and compares
what it reports with what Athena reports for the same step.

[`reference/regions_and_voxels.txt`](reference/regions_and_voxels.txt) holds the messages of
`RegionCreator` and `VoxelDensityTool` in the log of the reference simulation: the volume names of
the region lists that match no volume, and the voxel densities set. The log is that of `Sim_tf.py`
of Athena 25.0.62 with the configuration of tag s4676 (`FullG4MT_QS`, `ATLAS-P2-RUN4-05-00-00`,
`OFLCOND-MC21-SDR-RUN4-05`), run on 2026-12-20 with no CERN account. The lines are the ones the
`grep` of the test extracts, in their order. Since the messages name the volumes that exist and the
ones that do not, they check the volume names, the regions and the voxel densities at once.

The test also checks that each of the 20 LAr alignment keys is applied to exactly one transform.
