#pragma once
// Firmware reçu par le portail : le chargeur d'amorçage revient tout seul à
// l'ancien s'il redémarre avant d'avoir été validé. On ne le valide qu'au
// moment de sa première mise en veille (ou redémarrage voulu) : un firmware qui
// plante avant est donc remplacé par le précédent.
void otaConfirmRunning();
