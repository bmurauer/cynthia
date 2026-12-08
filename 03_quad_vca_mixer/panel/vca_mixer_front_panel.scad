include <eurorack.scad>

 difference() {
     panel(hp(14));
     
     euroRackMountHoles(1, 1);
     euroRackMountHoles(10, 10); 
       
     jack(9, 19.75);
     jack(9, 29.75);
     pot(9, 40.25);
     jack(9, 87);
     
     jack(26, 19.75);
     jack(26, 29.75);
     pot(26, 40.25);
     jack(26, 87);
     
     jack(43, 19.75);
     jack(43, 29.75);
     pot(43, 40.25);
     jack(43, 87);
     
     jack(60, 19.75);
     jack(60, 29.75);
     pot(60, 40.25);
     jack(60, 87);
     
     pot(51.75, 103.75);
     jack(63.5, 103.75); 
 }