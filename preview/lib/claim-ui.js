/* Ablehnungsgründe beim Beanspruchen: der Kern liefert einen Status, die Seite
   sagt in einem Satz, was er bedeutet. */
const HINTS = {
  [-11]: "Die Region gehört schon dir.",
  [-12]: "Nur eine Nachbarregion lässt sich beanspruchen.",
  [-13]: "Die Garnison ist stärker als deine Siedlung.",
  [-6]: "Es fehlt an Steinen oder an der Tagesration.",
};

export function claimHint(status) {
  return HINTS[status] || "Der Anspruch wurde abgelehnt.";
}
