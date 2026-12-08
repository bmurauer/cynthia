include <eurorack.scad>

 difference() {
     panel(hp(8));
     
     euroRackMountHoles(0, 0);
     euroRackMountHoles(5, 5); 
       
     jack(6, 20.875);
     pot(18, 20.875);
     pot(32, 20.875);
     
     jack(6.984, 39.875);
     linswitch(28.5, 39.875, 90);
       
     jack(6.9, 52.375);
     pushButton(22.5, 52.375);
     switch(34, 52.375);
     
     jack(7, 66.875);
     pot(27.25, 66.875);
     
     jack(6, 83.875);
     pot(18, 83.875);
     pot(32, 83.875);
     
     jack(6, 106.891);
     jack(15.5, 106.875);
     jack(25, 106.875);
     jack(34.5, 106.875);
 }