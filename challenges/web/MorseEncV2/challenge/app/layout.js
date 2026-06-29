export const metadata = {
  title: 'MorseEncV2 - Encodeur de Code Morse',
  description: 'Traduis tes messages en code Morse au camp de jour!',
}

export default function RootLayout({ children }) {
  return (
    <html lang="fr">
      <body>{children}</body>
    </html>
  )
}
