import ServerForm from './ServerForm'
import Footer from './Footer'

export default function Home() {
  return (
    <main style={{
      fontFamily: 'system-ui',
      maxWidth: '700px',
      margin: '0 auto',
      padding: '2rem',
      backgroundColor: '#faf8f2',
      minHeight: '100vh',
    }}>
      <h1 style={{ color: '#1a472a', marginBottom: '0.25rem', fontSize: '2.2rem' }}>
        MorseEncV2
      </h1>
      <p style={{ color: '#555', marginTop: '0.25rem', fontSize: '1.05rem', lineHeight: '1.6' }}>
        Le transmetteur officiel du camp de jour. Encode tes messages de fa&ccedil;on s&eacute;curis&eacute;e.
      </p>
      <ServerForm />
      <Footer />
    </main>
  )
}
